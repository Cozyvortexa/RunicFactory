# ADR-094 — Sauvegarde du réseau de mana et menu de sauvegarde

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-12
- **Fonctionnalité** : sauvegarde (`ADR/sauvegarde/`)
- **Tâches roadmap** : M25
- **Complète** : ADR-091

## Contexte
ADR-091 a posé le socle C++ (`ISaveableActor`, `URunicSaveSubsystem`, `URunicSaveLibrary`), maintenant compilé : `/Script/RunicFactory.RunicSaveSubsystem` et `/Script/RunicFactory.SaveableActor` existent (vérifié dans l'éditeur). Restait à brancher le réseau de mana (ADR-078, 082, 084 : liens recalculés, seuls les liens interdits par le joueur sont des données) et à offrir un moyen de déclencher sauvegarde et chargement. Décisions v1 : plusieurs emplacements (un slot « Manuel » plus l'autosave en rotation `Autosave_0..2`), chargement dans le même niveau. Le personnage (`BP_FirstPersonCharacter`) ne doit pas être modifié ici.

## Décision
### Données sauvegardées (clés des `Values`)
| Classe | Clé | Valeur |
|---|---|---|
| `BP_ManaPylon` | `Blocked.<SaveId>` | `<SaveId>` du pylône dont le lien est interdit (une clé par lien interdit) |
| `BP_ManaGenerator` | `Active` | `bActive` (`SaveBool`) ; défaut `true` à la lecture |
| `BP_FortuneGenerator` | `Fuel` | `FuelWood` (bois restant, `SaveInt`) |
| `BP_FortuneGenerator` | `Burn` | `BurnTimeLeft` (combustion en cours, `SaveFloat`) ; l'état actif se déduit de `BurnTimeLeft > 0`, `TargetMachine` est recalculée par le générateur |

Écart avec le plan d'ADR-091 (une clé `Blocked` en liste jointe) : une clé par lien interdit, car un `GetSaveData` Blueprint est `const` et ne peut pas accumuler une chaîne dans une variable locale. Une clé par pylône bloqué évite toute concaténation et reste tolérante (absence de clé = aucun lien interdit). Le lien est symétrique (`SetLinkBlocked`), donc chaque pylône de la paire écrit l'autre : la restauration est idempotente.

### Restauration des liens interdits
`ApplySaveData` mémorise la map reçue dans `PendingValues` (le `SaveId` d'un autre pylône n'est pas encore résolvable à ce stade). `OnAfterLoad` (appelé quand tous les acteurs existent) parcourt les clés de `PendingValues`, garde celles qui commencent par `Blocked.`, en déduit le `SaveId`, retrouve l'acteur avec `FindActorBySaveId`, le convertit en `ManaPylon` et appelle `SetLinkBlocked(autre, vrai)`. Le sous-système appelle ensuite `MarkTopologyDirty` (ADR-091 étape 5) : les liens sont recalculés en tenant compte des interdits.

### Menu de sauvegarde `WBP_SaveMenu`
Widget créé à l'exécution (Create Widget + Add to Viewport), au centre de l'écran : titre « Sauvegarde », boutons « Sauvegarder » (`SaveToSlot "Manuel"`, puis rafraîchit l'horodatage), « Charger » (`LoadFromSlot "Manuel"`, puis ferme le menu ; grisé si `DoesSaveExist("Manuel")` est faux), texte du dernier horodatage (`GetSlotInfo`, « Aucune sauvegarde » sinon) et « Fermer ».
- À l'ouverture (`Construct`) : `RefreshInfo`, curseur de souris visible, mode d'entrée « UI seulement » avec focus sur le widget (mêmes effets que `SetHudMode` des panneaux, mais sans dépendre du personnage).
- `CloseMenu` : curseur masqué, mode « Jeu seulement », `RemoveFromParent`.

### Comment ouvrir le menu (à brancher par qui édite le personnage)
Depuis `BP_FirstPersonCharacter` (ou le PlayerController), sur une action d'entrée : `Create Widget` (classe `/Game/Widgets/Save/WBP_SaveMenu.WBP_SaveMenu_C`, Owning Player = le contrôleur) puis `Add to Viewport`. Mémoriser la référence dans une variable et la tester (`IsValid`) pour ne pas ouvrir deux menus ; `CloseMenu` s'occupe de la fermeture. Touches proposées : **Échap** = ouvrir/fermer le menu, **F5** = sauvegarde rapide (`GetSaveSubsystem` puis `SaveToSlot "Manuel"`), **F9** = chargement rapide (`LoadFromSlot "Manuel"` si `DoesSaveExist`). Prévoir aussi, au `BeginPlay` du joueur, `StartAutosave(300, 3)` (ADR-091). Les données du joueur (inventaire, mana, position) passent par `OnBeforeSave` / `OnLoadFinished` du sous-système, hors périmètre ici.

## Réalisation
- `/Game/Blueprint/Mana/BP_ManaPylon` : interface `SaveableActor` ; variables `SaveBuf` et `PendingValues` (`Map<Name,String>`) ; fonction `GetSaveData` (boucle sur `GetCandidatePylons`, `IsLinkBlocked`, `GetSaveIdOf`) ; événements `ApplySaveData` et `OnAfterLoad`. Compilé, 0 erreur, sauvegardé.
- `/Game/Blueprint/Mana/BP_ManaGenerator` : interface, `GetSaveData` (`Active`), `ApplySaveData` (`bActive`). Compilé, 0 erreur, sauvegardé.
- `/Game/Blueprint/Factory/BP_FortuneGenerator` : interface, `GetSaveData` (`Fuel`, `Burn`), `ApplySaveData`. Compilé, 0 erreur, sauvegardé.
- `/Game/Widgets/Save/WBP_SaveMenu` : nouveau, compilé, 0 erreur, sauvegardé. Widgets nommés `SaveButton`, `LoadButton`, `CloseButton`, `TimestampText`.
- Les événements `OnBeforeSave` des trois classes restent vides (non nécessaires).

## Reste à faire
- Test en jeu : poser deux pylônes, interdire un lien, sauvegarder, charger, vérifier que le lien reste interdit ; générateur de fortune avec du bois en combustion ; générateur de mana désactivé.
- Brancher l'ouverture du menu et F5 / F9 / Échap dans le personnage (interdit ici), et `StartAutosave`.
- Après chargement, le générateur de fortune ne relance pas d'effets visuels éventuels (aucun connu) ; vérifier que `BurnTimeLeft` repris reprend bien la consommation au `Tick`.
- Liste de slots (autosaves) dans le menu : seul « Manuel » est exposé en v1.
- Les liens interdits vers un pylône hors de portée de liaison (absent de `GetCandidatePylons`) ne sont pas sauvegardés.
- Mise en forme du menu à affiner (thème graphique, textes accentués).
