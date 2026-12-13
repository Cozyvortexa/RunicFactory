# ADR-091 — Sauvegarde et chargement (socle C++ et plan Blueprint)

- **Statut** : socle C++ écrit (non compilé) ; Blueprints à brancher (étape 2)
- **Date** : 2026-12-12
- **Fonctionnalité** : sauvegarde (`ADR/sauvegarde/`)
- **Tâches roadmap** : M25

## Contexte
Le GDD (MVP : « Sauvegarde et chargement » ; points techniques : « sérialisation de l'usine entière, avec sauvegarde automatique ») demande de sauvegarder le joueur et l'usine. État du projet :
- Machines de la famille `BP_BaseFactory` (parent `Actor`) : `ManaStorage`, `MaxManaStorage`, `Progress`, `MachineState`, `CraftInProgress` ; `BP_IO_Factory` ajoute `InputStorage`, `OutputStorage` (structs `InventorySlot`, pas des `UInventoryComponent`, ADR-048) et la recette (`FocusRecipe` / `Recipes`, `Set focus recipe`). Forge, scierie, fonderie en héritent.
- `BP_BasicStorage` (coffre) : seul à posséder un `UInventoryComponent` (`Inventory`, 27 slots) ; `GetInventorySlots()` lit, `AddItemToSlot` / `AddItem` écrivent (privé : `inventorySlots`).
- `BP_Extractor` : `InternalStorage` (struct).
- `AABeltConveyor` (C++) : `itemsOnBelt` (`FBeltItem` : itemID, distance, mesh) et `ItemIndexToItem` privés ; `BeltTier` (1..3) via `SetBeltTier` (ADR-086) ; la spline vient de la construction (ADR-001..012).
- Mana (ADR-078..089) : `AManaPylon` (liens recalculés automatiquement, `BlockedLinks` privé, `SetLinkBlocked`, `IsLinkBlocked`, `GetCandidatePylons`), `AManaGenerator` (`bActive`), `UManaNetworkSubsystem::MarkTopologyDirty`. Les liens actifs ne se sauvegardent pas : ils sont recalculés ; seuls les liens interdits sont des données du joueur.
- Joueur : `BP_FirstPersonCharacter` (inventaire `UInventoryComponent`, mana, position). Non modifié ici.

## Décision
### Quoi sauvegarder
| Domaine | Données (clé → valeur texte) |
|---|---|
| Joueur (globales) | `Player.Location`, `Player.Rotation`, `Player.Mana`, `Player.Inv.<i>` (`Item:Qté` par slot, vide si case vide), `Tier.Current` (progression) |
| Machine `BP_BaseFactory` | `Mana` (ManaStorage), `Progress`, `State`, `CraftInProgress` |
| `BP_IO_Factory` (+ Forge, Scierie, Fonderie) | `Recipe` (nom de recette), `In` (`Item:Qté`), `Out` (`Item:Qté`) |
| `BP_Extractor` | `Store` (`InternalStorage`), état de gisement si nécessaire |
| `BP_BasicStorage` | `Slot.<i>` pour chaque case non vide |
| Convoyeur (belt) | `Tier`, `Items` (liste `Item:distance`), `Path` (points de spline, voir plus bas) |
| `AManaPylon` | `Blocked` (liste de `SaveId` des pylônes dont le lien est interdit), `Tripped` |
| `AManaGenerator` / `BP_FortuneGenerator` | `Active`, `Fuel` (bois restant, durée de combustion) |
Tout acteur sauvegardé porte aussi sa classe et son transform (donc sa case de grille : la case se déduit de la position, la grille ne stocke rien de plus tant qu'aucun BuildGrid C++ n'existe).

### Format
- Un `URunicSaveGame` (`USaveGame`) par slot : `SaveVersion`, `Timestamp`, `TArray<FSavedActorData> Actors`, `TMap<FName,FString> GlobalValues`.
- `FSavedActorData` : `SaveId` (FName, `S00001`...), `ClassPath` (chemin complet de la classe, ex. `/Game/Blueprint/Factory/BP_Forge.BP_Forge_C`), `Transform`, `Values` (`TMap<FName,FString>`).
- Pourquoi des textes : un seul schéma pour tous les Blueprints, pas de struct par machine, tolérant aux champs ajoutés ou absents (valeur par défaut). Helpers de conversion : `URunicSaveLibrary` (`SaveInt/LoadInt`, `SaveFloat`, `SaveBool`, `SaveVector`, `SaveItemStack`/`LoadItemStack` (`Item:Qté`), `SaveStringList`/`LoadStringList`, `FindValue`).
- Un slot = un fichier dans `Saved/SaveGames/`. Slots : `Slot_1..Slot_3` (manuels), `Autosave_0..2` (rotation), `Quick` (quick save).

### Capture et restauration (interface `ISaveableActor`)
Quatre `BlueprintNativeEvent` : `GetSaveData(OutValues)` (const), `ApplySaveData(InValues)`, `OnBeforeSave()`, `OnAfterLoad()`. Une classe Blueprint les implémente en ajoutant l'interface `SaveableActor` (Class Settings). Les sous-classes héritent de l'implémentation de leur parent et l'étendent (appel au parent).

`URunicSaveSubsystem` (`UGameInstanceSubsystem`, accès `GetSaveSubsystem`) :
- `SaveToSlot` : diffuse `OnBeforeSave` (le joueur y remplit `SetGlobalValue`) ; liste les acteurs du monde implémentant l'interface (hors acteurs enfants et acteurs portant le tag `NoSave`, ex. aperçus de pose) ; attribue les `SaveId` ; `OnBeforeSave` de chaque acteur ; `GetSaveData` ; écrit avec `SaveGameToSlot` ; diffuse `OnSaveFinished(bool)`.
- `LoadFromSlot` (ordre) : (1) charge et vérifie la version ; (2) détruit tous les acteurs sauvegardables ; (3) pour chaque entrée : `StaticLoadClass`, `SpawnActor` (collision ignorée, transform exact) puis `ApplySaveData` ; (4) quand tous existent : `OnAfterLoad` de chacun (références par `FindActorBySaveId` : liens interdits des pylônes) ; (5) `UManaNetworkSubsystem::MarkTopologyDirty` (liens de pylônes recalculés, puis les liens interdits agissent car posés en 4) ; (6) diffuse `OnLoadFinished(bool)` : le joueur relit ses données avec `GetGlobalValue` et se replace.
- Le BeginPlay du Blueprint s'exécute avant `ApplySaveData` : ce dernier doit donc écraser les valeurs initiales (ex. `ManaStorage`) et rafraîchir ce qui dépend (widgets, barre de progression, `MachineState`, relancer la minuterie de craft si `CraftInProgress`).
- Joueur : n'implémente pas l'interface (il ne doit pas être détruit) ; il utilise `OnBeforeSave` / `OnLoadFinished` et `GlobalValues`.

### Autosave
`StartAutosave(IntervalSeconds, SlotCount)` : minuterie du `GameInstance`, rotation `Autosave_0..N-1`. Proposition : toutes les 5 minutes, 3 slots, démarrée au BeginPlay du joueur. Aucune sauvegarde pendant un chargement.

### Versionnage
`CurrentSaveVersion = 1` (constante C++). Une sauvegarde de version supérieure est refusée ; une version inférieure sera convertie dans `LoadFromSlot` (zone « Migrations »). Toute clé absente prend la valeur par défaut, donc ajouter une donnée ne casse pas les anciens slots. Une classe ou un item disparu est ignoré avec un avertissement dans le log (`LogRunicSave`).

## À implémenter côté Blueprint (étape 2, un par classe)
1. `BP_BaseFactory` : interface `SaveableActor` ; `GetSaveData` (Mana, Progress, State, CraftInProgress) ; `ApplySaveData` (écrase, puis `RegisterToManaNetwork` n'est pas à refaire : fait par BeginPlay).
2. `BP_IO_Factory` : étend avec recette (`Set focus recipe` à la reprise), `InputStorage`, `OutputStorage` ; reconstruire `FocusRecipe` / widget ; relancer `TryStartCraft` si besoin.
3. `BP_Extractor` : `InternalStorage` (+ gisement visé si c'est une donnée).
4. `BP_BasicStorage` : boucle sur `Inventory.GetInventorySlots` ; à la reprise `AddItemToSlot` dans chaque index (nécessite la table `DT_Items` pour reconstruire l'`ItemBase` à partir du nom).
5. `BP_Belt` / `AABeltConveyor` : décision à prendre (voir questions) ; ajouter en C++ l'implémentation de `ISaveableActor` (accès au privé `itemsOnBelt`) est la voie recommandée.
6. `BP_ManaPylon` : `GetSaveData` écrit `Blocked` via `IsLinkBlocked` sur `GetCandidatePylons` et `GetSaveIdOf` ; `OnAfterLoad` relit et appelle `SetLinkBlocked`.
7. `BP_ManaGenerator`, `BP_FortuneGenerator` : `bActive`, combustible.
8. `BP_FirstPersonCharacter` (à confier à qui édite le personnage) : `OnBeforeSave` (écrire inventaire, mana, position) et `OnLoadFinished` (restaurer). Menu de pause avec Sauvegarder / Charger et appel de `StartAutosave`.
9. Les ports (`BP_InputPort` / `BP_OutputPort`, acteurs enfants) ne se sauvegardent pas : ils sont recréés par la machine.
Travail après compilation du C++ : recompiler, ajouter l'interface aux Blueprints ci-dessus, tester un aller-retour (poser une chaîne extracteur - belt - forge - coffre - pylône - générateur, sauvegarder, quitter, charger, comparer), puis écrire l'ADR de réalisation.

## Conséquences
- + Un seul mécanisme générique ; ajouter un bâtiment = ajouter l'interface et deux fonctions.
- + Aucune dépendance de module nouvelle (Engine seulement).
- − Les acteurs sont recréés (pas de patch en place) : BeginPlay de chaque machine rejoué, coût proportionnel à la taille de l'usine (acceptable au MVP ; à étaler sur plusieurs frames si des centaines de machines).
- − Les acteurs placés à la main dans le niveau et implémentant l'interface seraient aussi détruits puis recréés.
- − `FBeltItem` ne contient que mesh, itemID et distance : les `FItemBase` associés sont dans `ItemIndexToItem` ; pas de sérialisation sans accès C++.
- − Non testé (compilation et jeu).

## Questions ouvertes
1. Les belts : les poser depuis leur chemin de cases (rejouer la construction, ADR-008) ou sauvegarder la spline (points) ? Sauvegarder la spline évite de dépendre de la construction mais demande de recréer les ports et leurs connexions (ADR-041).
2. Les connexions port-à-port (belt <-> machine) sont-elles recalculées au BeginPlay ou à stocker (`SaveId` du voisin) ?
3. Faut-il sauvegarder les gisements restants (extraction) et les caisses au sol (ADR-039) ?
4. Slot unique avec écrasement ou plusieurs slots visibles dans un menu ? (Le code gère les deux.)
5. Chargement : rester dans le même niveau (implémenté) ou rouvrir le niveau puis charger (plus propre pour l'état des widgets) ?
6. Étaler la recréation sur plusieurs frames quand l'usine est grande.
