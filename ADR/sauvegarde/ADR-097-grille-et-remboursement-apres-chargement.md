# ADR-097 — Grille et remboursement après chargement

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-13
- **Fonctionnalité** : sauvegarde (`ADR/sauvegarde/`)
- **Tâches roadmap** : M25, M07
- **Corrige** : ADR-091 à 096

## Contexte
Après F5 puis F9, `URunicSaveSubsystem` détruit tous les acteurs sauvegardables et les recrée par `SpawnActor` + `ApplySaveData`. Deux symptômes :
1. Les cases de la grille restent « déjà prises » (impossible de reposer un tapis à l'ancien emplacement ; cases extracteur-fonderie bloquées) alors que les tapis ont été recréés.
2. À la démolition après chargement, le log répète « Accessed None trying to read property Target in not an UClass » dans `BPC_GridPlacer:RefundBuilding` (nœuds `GiveOrDrop` et `Branch` du ForEachLoop), avec `itemSlot.item.MaxStackSize : 0`.

## Cause
- L'occupation est `BP_BuildGrid.Occupied` (`Map<int, Actor>`, clé = `CellKey(cellule)`), alimentée par `RegisterCells` (appelée par `PlaceActor`, `PlaceNewActor` et `BuildBeltFromPath` pour chaque case du `BeltPath`) et vidée par `UnregisterActor` / `RemoveActor` (appelés par `RemoveTargeted`). Le sous-système de sauvegarde ne passe par aucun de ces chemins : les entrées de la map restent, leur valeur devient `None` (acteur détruit), et les acteurs recréés ne sont jamais inscrits.
- `BP_BuildGrid.GetActorAtCell` renvoyait `bFound = Map.Find(...)` sans tester la validité de la valeur : sur une case périmée, `bFound = true` et `FoundActor = None`. `RemoveTargeted` appelait alors `RefundBuilding(Target = None)` : toutes les lectures (`Get Class`, `Get Components By Class`, cast, `GiveOrDrop`) produisaient les « Accessed None » et un slot vide (`MaxStackSize 0`). Le symptôme 2 est donc une conséquence directe du symptôme 1.
- La donnée de remboursement n'est PAS une variable posée au placement : `RefundBuilding` retrouve la ligne de `DT_Items` en comparant la classe de l'acteur (`Get Class` = colonne classe) ; rien à restaurer. Un tapis rembourse `Max(1, PathCenters.Length)` et vide ses objets (`GetItemFromBelt` / `RemoveItemFromBelt`).

## Décision
Recalculer l'occupation depuis le monde après chaque chargement, et rendre la lecture de la grille et le remboursement tolérants aux références nulles. Pas de libération par `EndPlay` des acteurs : le recalcul complet est plus simple et couvre aussi les cases périmées existantes.

## Réalisation
- `/Game/Blueprint/Grid/BP_BuildGrid` :
  - nouvelle fonction publique `RebuildOccupancyFromWorld` : `Map Clear` sur `Occupied` ; `GetAllActorsWithInterface(BPI_GridPlaceable)` ; pour chaque acteur qui n'est pas un `BP_Belt` : `GetPlacementData` (empreinte), pas de rotation = `(Round(Yaw/90)+4) % 4`, `RotateFootprint`, cellule minimale = `WorldToCell(Location - Empreinte*CellSize/2 + CellSize/2)` (XY), puis `RegisterCells(acteur, cellule, empreinte pivotée)` ; ensuite `GetAllActorsOfClass(BP_Belt)` : `RestorePathFromSpline` (idempotent, ADR-092) puis, pour chaque centre de `PathCenters`, `RegisterCells(tapis, WorldToCell(centre), (1,1))`.
  - `GetActorAtCell` : `bFound = Find.ReturnValue AND IsValid(Find.Value)` (une case périmée est donc libre en lecture).
- `/Game/Blueprint/Grid/BPC_GridPlacer` :
  - fonction publique `RebuildOccupancyFromWorld` (`EnsureGrid`, si `Grid` valide appelle celle de la grille) ;
  - `BeginPlay` : après `EnsureGrid`, `Bind Event` sur `GetSaveSubsystem().OnLoadFinished` (événement `OnLoadFinishedGrid`) puis `Delay 0,3 s` puis `RebuildOccupancyFromWorld`. Le délai laisse passer `OnAfterLoad` de `BP_Belt` (ADR-092, reconstruction de `PathCenters`/`InputPos`/`OutputPos`). Le `Bind Event` est un AddDelegate dynamique (unique par objet) : pas de double liaison ; le composant détruit avec le niveau se délie seul ;
  - `RefundBuilding` : garde `IsValid(Target)` en tête (sinon retour `bRefunded = false`, sans exception) avant le cast `ABeltConveyor` ; le reste du graphe est inchangé.
- Les deux Blueprints sont compilés (0 erreur, 0 avertissement) et sauvegardés. `BP_FirstPersonCharacter`, `BP_Belt`, `ABeltConveyor`, `BP_BasicStorage` et les widgets n'ont pas été touchés. Aucun C++.

## Reste à faire
Test en jeu : poser deux tapis reliés (extracteur - fonderie), F5, détruire, F9, reposer un tapis sur l'ancien emplacement (doit être possible), vérifier que les cases d'un tapis rechargé sont prises (poser dessus doit être refusé), démolir un tapis, une machine 1x1 et une machine 2x2 rechargés : remboursement correct et aucun « Accessed None » dans le log.
Points de vigilance :
- La cellule minimale des bâtiments est déduite de la position avec `PivotOffset` ignoré ; si un bâtiment a un pivot non nul, comparer avec `GetPlacementTransform` et corriger la formule (décalage d'une case possible).
- Les bâtiments ne passant pas par `BPI_GridPlaceable` ne sont pas réinscrits ; un `BP_Belt` implémentant l'interface est traité uniquement par son chemin.
- Pas de `RebuildOccupancyFromWorld` à la destruction normale : celle-ci passe toujours par `RemoveTargeted`.
- Si `GiveOrDrop` doit aussi être robuste à un joueur nul, ajouter une garde `IsValid` sur la référence joueur dans cette fonction (non nécessaire pour les logs observés).
