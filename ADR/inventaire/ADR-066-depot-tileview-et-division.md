# ADR-066 — Dépôt sur les cases de TileView via le widget parent, et division de pile

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-11
- **Fonctionnalité** : inventaire (`ADR/inventaire/`)
- **Tâches roadmap** : M06, M09
- **Corrige** : ADR-061, ADR-065 — **Complète** : ADR-064

## Contexte

Le glisser-déposer de l'inventaire (ADR-059, 061, 063, 065) repose sur `WBP_InventorySlot` :
`OnMouseButtonDown` → `Detect Drag If Pressed`, `OnDragDetected` crée `BP_InventoryDragOp`
(SourceIndex, SourceInventory, SourceRole, SourceMachine), `OnDrop` applique le dépôt selon
`MachineRole` (0 joueur, 1 entrée machine, 2 sortie machine).

Test en jeu après recompilation :
- OK : case joueur → case d'ENTRÉE machine (un `WBP_InventorySlot` posé à la main, hors TileView).
- KO, sans erreur au log : tout dépôt SUR une case joueur affichée par une TileView (déplacement
  interne, entrée machine → inventaire, sortie machine → inventaire). Le glisser démarre bien.

Par ailleurs ADR-064 a ajouté en C++ `UInventoryComponent::SplitSlot(from, amount = -1, to = -1) -> int32`
(amount ≤ 0 : la moitié ; to = -1 : premier slot vide), qui n'était encore branché à aucune interface.

## Cause

Supposée, non prouvée : le seul cas qui marche est une case hors TileView, et tous les cas KO sont
des entrées de TileView. Le `OnDrop` du slot, dont la logique a été relue et jugée correcte, n'est
donc probablement jamais appelé quand la case est une entrée de TileView : la ligne de table Slate
(`STableRow` / `SObjectTableRow`) ou la TileView reçoit le dépôt à la place. Le démarrage du glisser
n'est pas touché, car `OnMouseButtonDown` / `OnDragDetected` passent bien par l'entrée.

## Décision

1. **Factoriser** la logique de dépôt dans une fonction publique de `WBP_InventorySlot` :
   `HandleDrop(Operation : DragDropOperation, bShift : bool) -> bHandled : bool`.
   Le `OnDrop` du slot se limite à appeler `HandleDrop(Operation, Is Shift Down(PointerEvent))`.
2. **Gérer le dépôt dans le widget parent** qui contient la TileView (`WBP_PlayerInventory` et
   `WBP_BaseFactoryWidget`, la grille joueur de l'interface machine) : le parent override
   `OnDrop`, cherche l'entrée affichée qui se trouve sous le curseur et lui délègue `HandleDrop`.
   Un dépôt non géré par la ligne remonte (bubbling) le long du chemin de widgets jusqu'à ce parent.
3. **Division de pile** (ADR-064) :
   - clic droit sur une case joueur → `SplitSlot(SlotIndex, -1, -1)` (moitié vers le premier slot vide) ;
   - Maj + dépôt d'une case joueur sur une autre case du même inventaire →
     `SplitSlot(SourceIndex, -1, SlotIndex cible)` au lieu de `MoveSlot`.
   La logique du clic droit est dans une fonction publique `HandleRightClick() -> bHandled`, pour que
   le parent puisse l'appeler s'il le faut un jour, comme pour le dépôt.

## Réalisation

Tout a été fait en Blueprint, sans C++ et sans toucher à `BP_IO_Factory` ni à `BP_InventoryDragOp`.
Les trois Blueprints compilent sans erreur ni avertissement et sont sauvegardés. Aucun Print String.

**`/Game/Widgets/WBP_InventorySlot`**
- Nouvelle fonction publique `HandleDrop(Operation, bShift) -> bHandled`. C'est la reconstruction
  fidèle de l'ancien `OnDrop` : Cast `BP_InventoryDragOp` → Switch `MachineRole` :
  - **0** : IsValid(SlotData) → Switch `SourceRole` :
    - 0 : IsValid(SourceInventory) → même inventaire ? oui → `bShift` ? `SplitSlot(SourceIndex, -1, SlotIndex)` :
      `MoveSlot(SourceIndex, SlotIndex)` ; non → `SourceInventory.TransferSlot(SourceIndex, OwnerInventory, -1)` ;
    - 1 / 2 : IsValid(SourceMachine) → `TakeInputToInventory` / `TakeAllToInventory(OwnerInventory)`,
      puis, si le Payload est un `WBP_InventorySlot` dont le `MachineWidget` est valide :
      `Update OutputSlot` + `Update InputSlot` ;
  - **1** : IsValid(SourceInventory) ET IsValid(MachineRef) → `MachineRef.DepositFromInventory(SourceInventory, SourceIndex)`,
    puis, si `MachineWidget` est valide : `Update InputSlot` + `Update OutputSlot` ;
  - échec du cast, rôle inconnu ou référence invalide → `false`.
- `OnDrop` : `HandleDrop(Operation, Is Shift Down(PointerEvent))` → Return. Les 47 anciens nœuds
  ont été supprimés. Un second nœud Return, qu'on ne peut pas supprimer, reste isolé et ne fait rien.
- Nouvelle fonction publique `HandleRightClick() -> bHandled` : IsValid(SlotData) ET `MachineRole == 0`
  ET IsValid(OwnerInventory) → `OwnerInventory.SplitSlot(SlotIndex, -1, -1)` → `true`, sinon `false`.
- `OnMouseButtonDown` : `Get Effecting Button(MouseEvent) == Right Mouse Button` → `HandleRightClick` ;
  s'il renvoie `true` → Return `Handled`. Sinon, et pour tout autre bouton, on garde
  `Detect Drag If Pressed` (Left Mouse Button), comme avant.

**`/Game/Widgets/WBP_PlayerInventory`** et **`/Game/Widgets/Factory/WBP_BaseFactoryWidget`**
- Override de `OnDrop` : `Inventory_TileView.Get Displayed Entry Widgets` → For Each →
  `Is Under Location(Get Cached Geometry(entry), Get Screen Space Position(PointerEvent))` →
  Cast `WBP_InventorySlot` → `HandleDrop(Operation, Is Shift Down(PointerEvent))` → Return de son
  résultat. Si aucune case n'est trouvée, on renvoie `false`.
- Visibilité de la racine : rien n'a été modifié. Un événement de dépôt remonte par tous les ancêtres
  du widget touché sous le curseur (la ligne de la TileView), quelle que soit la visibilité de la racine.
  Le parent n'a donc pas besoin d'être lui-même hit-testable. À revoir seulement si le test en jeu
  montre que l'override n'est pas appelé.

**Vérifications**
- `SplitSlot` est bien exposée aux Blueprints (`/Script/RunicFactory.InventoryComponent`, entrées `from`, `amount`, `to`).
- Clic droit : il n'est pas relayé par le parent, parce que `OnMouseButtonDown` de l'entrée est bien
  reçu (le glisser démarre). Si le clic droit ne fait rien en jeu, il faudra override `OnMouseButtonDown`
  dans les parents, sur le même modèle que le dépôt, en appelant `HandleRightClick`.

**Hors périmètre / restes**
- `WBP_Inv_Hotbar` (TileView) et `WBP_Player_Inventory_Widget` (TileView_0) utilisent aussi
  `WBP_InventorySlot` comme entrée, mais n'ont pas reçu l'override `OnDrop`. Le même problème y
  est probable.

**Test en jeu**
1. Inventaire joueur : glisser une case sur une autre case → déplacement ou échange (`MoveSlot`).
2. Même geste avec Maj enfoncé au moment du dépôt → la moitié de la pile va sur la case cible (`SplitSlot`).
3. Clic droit sur une pile de l'inventaire → la moitié va dans le premier slot vide.
4. Interface machine : case d'entrée → grille joueur (`TakeInputToInventory`), case de sortie →
   grille joueur (`TakeAllToInventory`) ; les cases machine se mettent à jour.
5. Non-régression : case joueur → entrée machine fait toujours démarrer le craft.
