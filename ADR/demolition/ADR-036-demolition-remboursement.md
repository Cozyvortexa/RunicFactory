# ADR-036 — Démolition avec remboursement de l'item du bâtiment

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : démolition (`ADR/demolition/`)
- **Tâches roadmap** : M08

## Contexte

- L'action `IA_RemoveBuilding` (touche **F** ; le GDD prévoit **X**) est gérée dans `BP_FirstPersonCharacter` (EventGraph) : `Started` → Branch sur `bIsPlacing` → (else) `GridPlacer.RemoveTargeted`.
- `BPC_GridPlacer.RemoveTargeted` fait un line trace caméra (portée `PlaceRange` = 3000), vérifie `BPI_GridPlaceable`, convertit le point d'impact en case (`BP_BuildGrid.WorldToCell` / `GetActorAtCell`), avec un repli sur `GetCursorGridPoint`, puis appelle `BP_BuildGrid.RemoveActor`. Il n'y avait **aucun remboursement**.
- Pose (ADR-009) : dans `BP_FirstPersonCharacter`, après `GridPlacer.ConfirmPlacement`, `HotBar_storage.RemoveItemAt(FocusItemIndex, LastPlacementCost)` consomme l'item du bâtiment depuis la hotbar (pour le belt, `LastPlacementCost` = nombre de cases).
- Les bâtiments sont des lignes de `DT_Items` (`/Game/Structure/Storage/DT_Items`, struct C++ `ItemBase`) avec la colonne `BuildingActorClass` : Storage → `BP_BasicStorage`, Belt → `BP_Belt`, Extractor → `BP_Extractor`, ManualFurnace → `BP_Furnace`, ManualForge → `BP_Forge`, ManualSawmill → `BP_Sawmill`, FortuneGenerator → `BP_FortuneGenerator`.
- Inventaire : `UInventoryComponent` (C++) expose `AddItem(item: FInventorySlot) → bool` (BlueprintCallable), déjà utilisé par le personnage sur `HotBar_storage`. `FInventorySlot` = `item` (ItemBase), `number` (int), `isEmpty` (bool).

## Décision

- Remboursement à 100 % : avant destruction, rendre au joueur l'item de la ligne `DT_Items` dont `BuildingActorClass` == classe de l'acteur visé.
- Quantité : 1 ; pour un `BP_Belt`, `max(1, Length(PathCenters))` (une case par centre de chemin), ce qui correspond au coût « 1 item par case » de la pose.
- Destination : `HotBar_storage` du `BP_FirstPersonCharacter` propriétaire du `BPC_GridPlacer` (même inventaire que celui débité à la pose).
- Recherche par parcours linéaire de `DT_Items` (`GetDataTableRowNames` + `GetDataTableRow`) : simple, la table fait 19 lignes.
- Inventaire plein : `AddItem` renvoie `false`, le bâtiment est **quand même détruit** et l'excédent est perdu (la caisse au sol relève de M06).
- La touche F n'est pas changée en X : écart avec le GDD laissé à l'arbitrage du développeur.

## Conséquences

- Plus de perte sèche à la démolition des bâtiments listés dans `DT_Items`. Un acteur `BPI_GridPlaceable` sans ligne correspondante est détruit sans remboursement (`bRefunded` = false).
- Le **contenu des stockages internes** (InputStorage/OutputStorage/InternalStorage, inventaires de `BP_BasicStorage`, fours, etc.) et les items transportés sur un belt **ne sont pas rendus** : ils sont perdus à la destruction (reste à faire).
- Inventaire plein ⇒ perte de l'item du bâtiment (en attendant M06). Le remboursement est ajouté via `AddItem` sans vérifier la place restante ni découper selon `MaxStackSize` (comportement dépendant de l'implémentation C++ de `AddItem`, non vérifiée ; un belt de plus de 100 cases dépasserait `MaxStackSize`).
- `BPC_GridPlacer` dépend désormais de `BP_FirstPersonCharacter` (cast du propriétaire) ; si le propriétaire n'est pas ce personnage, `AddItem` est appelé sur une référence nulle (log « Accessed None »), sans plantage.
- Hypothèse non vérifiée en jeu : `Length(BP_Belt.PathCenters)` = nombre de cases débitées à la pose (`LastPlacementCost`).

## Réalisation

Fichier modifié : `/Game/Blueprint/Grid/BPC_GridPlacer` (compilé sans erreur, sauvegardé). Aucun autre asset ni C++ modifié.

- Nouvelle variable `RefundCountTemp` (int, catégorie Placement).
- Nouvelle fonction `RefundBuilding(Target: Actor) → bRefunded: bool` :
  1. `RefundCountTemp = 1` ; `Cast To BP_Belt(Target)` → si succès, `RefundCountTemp = max(1, Length(PathCenters))`.
  2. `GetDataTableRowNames(DT_Items)` → `ForEachLoop` → `GetDataTableRow(DT_Items, RowName)` → `Break ItemBase` → `BuildingActorClass` (conversion soft class → class insérée automatiquement) `==` `GetObjectClass(Target)`.
  3. Si égal : `Make InventorySlot(item = ligne, number = RefundCountTemp, isEmpty = false)` → `Cast To BP_FirstPersonCharacter(GetOwner()).HotBar_storage.AddItem(...)` → retour `bRefunded = AddItem.ReturnValue` (sortie de boucle).
  4. Boucle terminée sans correspondance : `bRefunded = false`.
- `RemoveTargeted` : un appel `RefundBuilding(FoundActor)` est inséré avant chacun des deux `BP_BuildGrid.RemoveActor` (chemin trace direct et chemin de repli `GetCursorGridPoint`). La valeur de retour n'empêche pas la destruction.
- Non fait : restitution des stockages internes ; changement F→X ; test en PIE (interdit pendant cette session).
