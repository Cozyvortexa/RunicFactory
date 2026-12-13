# ADR-090 — Un tapis par tier dans le menu de construction

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-12
- **Fonctionnalité** : convoyeurs
- **Tâches roadmap** : M11, M07
- **Complète** : ADR-086

## Contexte
L'ADR-086 (réalisations 1 à 4) a ajouté les tiers de débit au C++ (`ABeltConveyor`) : `BeltTier` est en lecture seule dans Détails (`VisibleAnywhere`) et ne se change que par `SetBeltTier(int32)` (tier 1 = 2/s, tier 2 = 4/s, tier 3 = 8/s). Restait à pouvoir poser un tapis de tier 2 ou 3. Décision du développeur : un tapis par tier dans le menu de construction (B), avec une apparence différente par tier (non prioritaire).

Constats (lus dans les assets) :
- Le menu (ADR-047, 080) liste les lignes de `DT_Items` dont `BuildingActorClass` est valide ; `ItemName` sert de texte et de clé d'inventaire (`GetOwnedItemCount`, `BuildItemName`). La table n'a pas de colonne de nom affiché. `WBP_BuildMenu` ne contient aucun test sur le nom « Belt » : une nouvelle ligne apparaît sans le modifier.
- `DT_BuildCosts` (ADR-087) : clé = nom de ligne de `DT_Items`, colonnes `Category`, `CostItems`, `CostAmounts`. Le coût en ressources n'est pas encore appliqué à la pose (reste à faire de l'ADR-087) : la pose consomme toujours l'objet-bâtiment (`ItemName`).
- `BP_Belt` : EventGraph = BeginPlay -> Parent BeginPlay -> Set BeltSpline -> `ApplyTierSpeed` ; Tick -> `MoveItemsOnBelt` -> `TryTransferToNextBelt`. Aucun autre nœud ne touche à `speed` (la variable `BeltSpeed` n'est plus lue).
- `BPC_GridPlacer` : `StartPlacement` détecte le mode tapis par `Class Is Child Of (BP_Belt)` (donc une sous-classe passe), mais `BuildBeltFromPath` créait le tapis avec un `SpawnActor` dont la classe était figée sur `BP_Belt` : le choix de la ligne du menu aurait toujours donné un tapis de tier 1.
- Casts (`FindNeighborBelt`, `RefundBuilding`) : `Cast To BP_Belt` accepte les sous-classes. `RefundBuilding` retrouve la ligne par `Get Class == BuildingActorClass` (égalité exacte) : le remboursement d'un tapis tier 2 rend bien un `Belt_Tier2`.

## Décision
- Un Blueprint enfant de `BP_Belt` par tier (`BP_Belt_Tier2`, `BP_Belt_Tier3`), dont le BeginPlay appelle `SetBeltTier(n)` après le `Parent: BeginPlay` (qui applique le tier 1 puis est écrasé par `SetBeltTier`). Même graphe, mêmes composants : seul le tier et le matériau changent.
- Une ligne par tier dans `DT_Items` (`Belt_Tier2`, `Belt_Tier3`) et dans `DT_BuildCosts`, catégorie Transport. Convention ADR-080 conservée : nom de ligne = `ItemName` (clé d'inventaire). Le libellé « Tapis tier 2 (4/s) » n'est donc **pas** dans la table (il casserait la clé d'inventaire et la clé de `DT_BuildCosts`) ; le menu affiche `Belt_Tier2` / `Belt_Tier3`.
- `BuildBeltFromPath` fait désormais le spawn avec la classe passée à `StartPlacement` (`LastBuildClass`, repli sur `BP_Belt` si invalide), suivi d'un `Cast To BP_Belt` qui alimente les nœuds existants.
- Apparence : les tuyaux visibles (`ISM_PipeStraight`, `ISM_PipeElbow`) utilisaient `Verre_Violet` (instance de `FBXLegacyPhongSurfaceMaterial`). Deux instances teintées sont créées et appliquées dans les enfants : tier 2 bleu, tier 3 doré. Le support (`Metal_Sombre`) et la plaque ne changent pas.

## Réalisation
- `/Game/Blueprint/BP_Belt_Tier2` et `/Game/Blueprint/BP_Belt_Tier3` (parent `BP_Belt_C`) : EventGraph = Event BeginPlay -> Parent: BeginPlay -> `SetBeltTier(2)` / `SetBeltTier(3)` (graphe relu). Les événements Tick et ActorBeginOverlap appellent le parent (nœuds générés par l'éditeur). Compilés et sauvegardés, 0 erreur.
- `/Game/Mat/MI_BeltPipe_Tier2` (DiffuseColor 0.1/0.4/1, Emissive 0.08/0.32/0.8) et `/Game/Mat/MI_BeltPipe_Tier3` (DiffuseColor 1/0.75/0.1, Emissive 0.8/0.6/0.08), parent `FBXLegacyPhongSurfaceMaterial`, opacité 0,5 et brillance 90,25 comme `Verre_Violet`. Appliqués sur `ISM_PipeStraight` et `ISM_PipeElbow` des deux enfants (relu : `overridden: true`).
- `/Game/Structure/Storage/DT_Items` : lignes `Belt_Tier2` et `Belt_Tier3`, copie de `Belt` (MaxStackSize 100, `ItemType` Building, mesh = coude de tuyau, `Icone` None), `BuildingActorClass` = `BP_Belt_Tier2_C` / `BP_Belt_Tier3_C`. 21 -> 23 lignes.
- `/Game/Structure/Storage/DT_BuildCosts` (provisoire, à équilibrer) :

| Ligne | Catégorie | Coût |
|---|---|---|
| Belt | Transport | IronPlate × 1 (inchangé) |
| Belt_Tier2 | Transport | IronPlate × 3, Gear × 1 |
| Belt_Tier3 | Transport | IronPlate × 6, Gear × 3 |

- `/Game/Blueprint/Grid/BPC_GridPlacer`, fonction `BuildBeltFromPath` : `Get LastBuildClass` -> `IsValidClass` -> `Select` (option 0 = `BP_Belt_C`, option 1 = `LastBuildClass`) -> pin Class du `SpawnActor`, puis `Cast To BP_Belt` entre le spawn et `Set StartPortDir` ; les sorties du cast alimentent `Set StartPortDir`, `Set EndPortDir`, `CreateBeltFromPath`, `AutoLinkBelt` et le nœud de retour. `RegisterCells` garde la sortie Actor du spawn. Compilé et sauvegardé, 0 erreur. Le virage en L (`ComputeBeltPath`, `BuildLPath`) ne teste aucune classe exacte : inchangé.
- Non modifiés : `BP_FirstPersonCharacter`, `BP_Belt`, `WBP_BuildMenu`, tout le C++.

## Reste à faire
- **Tester en jeu** (PIE non lancé) : le tapis tier 2 / 3 apparaît dans le menu B ; poser un tapis par le menu ; `GetThroughputPerSecond()` doit valoir 2,0 (Belt), 4,0 (Belt_Tier2), 8,0 (Belt_Tier3) ; teinte bleue / dorée visible ; un tapis tier 2 posé en suivant un tapis tier 1 se relie bien (`ConnectToBelt`).
- **Avoir les items** : l'entrée est grisée tant que l'inventaire ne contient pas au moins un `Belt_Tier2` / `Belt_Tier3` (les items de départ du BeginPlay du personnage ne les donnent pas, fichier non modifiable ici). Le coût en ressources de `DT_BuildCosts` n'est pas encore prélevé (ADR-087, points 1 à 3) ; il faut une recette ou un don de test.
- **Nom affiché** : « Tapis tier 2 (4/s) » demande une colonne de nom affiché (C++, `FItemBase`) ou une table de textes, et une adaptation de `WBP_BuildMenuEntry`.
- Icône absente (comme `Belt`) ; mesh d'item identique.
- Chemin hérité dans `BP_FirstPersonCharacter` (`SpawnActor BP Belt` après `Set HaveFirstLink`, ligne `Belt` lue en dur) : toujours figé sur `BP_Belt` ; il n'est pas celui du menu B, mais il poserait un tapis de tier 1 s'il était réactivé.
- Jonction tier 1 -> tier 2 : au-delà de 4/s, vérifier que `ReceiveItem` ne limite pas le débit (remarque de l'ADR-086).
- Les avertissements « AttachTo ... Spline is not static » du log à la création viennent du composant `Spline` de `BP_Belt` (prévisualisation), pas de ces changements.
