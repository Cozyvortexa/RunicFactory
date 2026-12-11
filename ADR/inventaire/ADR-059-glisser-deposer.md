# ADR-059 — Glisser-déposer des items dans l'inventaire et bouton « Regrouper »

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : inventaire (`ADR/inventaire/`)
- **Tâches roadmap** : M06, M09
- **Complète** : ADR-056

## Contexte
`UInventoryComponent` (C++) expose en BlueprintCallable `MoveSlot(from, to) -> bool`, `TransferSlot(from, target, amount=-1) -> int32`, `StackAll()`. Chaque modification émet `OnInventoryChanged`, auquel `WBP_PlayerInventory` et `WBP_BaseFactoryWidget` sont déjà liés pour se rafraîchir (ADR-056). Ces fonctions n'étaient appelées par aucun menu : l'objet de données du slot (`BP_DisplayInventorySlot`) ne connaissait ni son index ni son inventaire, et `WBP_InventorySlot` ne gérait aucune entrée souris.

## Décision
- L'objet de données porte son contexte : `BP_DisplayInventorySlot` reçoit `SlotIndex` (int, défaut -1) et `OwnerInventory` (`InventoryComponent`). Ces deux valeurs sont renseignées dans les boucles de remplissage, y compris pour les slots vides.
- Le glisser-déposer suit le schéma UMG natif : `OnMouseButtonDown` → `Detect Drag If Pressed` (bouton gauche) ; `OnDragDetected` → opération `BP_InventoryDragOp` (parent `DragDropOperation`, variables `SourceIndex`, `SourceInventory`) ; `OnDrop` sur le slot cible.
- Règle de dépôt : si `SourceInventory == OwnerInventory` du slot cible → `MoveSlot(SourceIndex, SlotIndex)` (déplace, échange ou empile) ; sinon → `TransferSlot(SourceIndex, OwnerInventory cible, -1)` (le reste éventuel reste dans la source). `OnDrop` retourne true. On ne rafraîchit pas l'interface à la main : `OnInventoryChanged` le fait déjà.
- Bouton « Regrouper » (`StackAllButton`) dans `WBP_PlayerInventory` → `StackAll()` sur l'inventaire du joueur.
- Le Maj + clic (transfert rapide) est écarté : le slot ne connaît pas « l'autre » inventaire.

## Conséquences
- Tout nouveau remplisseur de TileView doit renseigner `SlotIndex` et `OwnerInventory`, sinon le drag part avec l'index -1 / un inventaire nul.
- Dans `WBP_BaseFactoryWidget`, `OwnerInventory` vaut **l'inventaire du joueur** (`PlayerRef.Inventory`), car c'est cet inventaire que la boucle « Add items to TileView » affiche (les deux appels passent `PlayerRef.Inventory → GetInventorySlots`). Si ce widget affiche un jour le stockage de la machine, il faudra passer l'inventaire au custom event et l'utiliser.
- Un dépôt hors d'un slot annule simplement le drag (comportement UMG par défaut).
- `TransferSlot` vers un inventaire plein ne déplace rien ; aucun retour visuel n'existe pour l'instant.
- `DefaultDragVisual` = le widget slot lui-même (pin exposé du Construct Object).

## Réalisation
- `/Game/Widgets/BP_DisplayInventorySlot` : variables `SlotIndex`, `OwnerInventory`.
- `/Game/Widgets/BP_InventoryDragOp` (nouveau, parent `/Script/UMG.DragDropOperation`) : `SourceIndex`, `SourceInventory` (Expose on Spawn).
- `/Game/Widgets/WBP_PlayerInventory` : `RefreshInventory` → après `Set Icone`, `Set SlotIndex` (Array Index de la boucle) puis `Set OwnerInventory` (paramètre `Inventory` de l'événement) avant `Add Item`. Bouton `StackAllButton` (texte « Regrouper », ajouté à la racine en (20, 20), 160×40 — **position à ajuster dans le designer**) ; OnClicked → Get Owning Player Pawn → Cast BP_FirstPersonCharacter → `Inventory.StackAll()`.
- `/Game/Widgets/Factory/WBP_BaseFactoryWidget` : « Add items to TileView », branche slot plein (après `Set Icone`) et branche slot vide (après `Construct Object`) → `Set SlotIndex` (Array Index) + `Set OwnerInventory` (`PlayerRef.Inventory`) avant `Add Item`.
- `/Game/Widgets/WBP_InventorySlot` :
  - variable `SlotData` (`BP_DisplayInventorySlot`), posée juste après le cast dans `Event On List Item Object Set` ;
  - override `OnMouseButtonDown` → `Detect Drag If Pressed` (PointerEvent = MouseEvent, DragKey = LeftMouseButton, widget = self) → retour ;
  - override `OnDragDetected` → `Construct Object` `BP_InventoryDragOp` (DefaultDragVisual = self) → `SourceIndex`/`SourceInventory` depuis `SlotData`, `Payload` = self → retour Operation ;
  - override `OnDrop` → Cast `BP_InventoryDragOp` → Branch (`SourceInventory == SlotData.OwnerInventory`) → `MoveSlot` / `TransferSlot(amount = -1)` → retour true (échec du cast → false) ;
  - `Border` et `imageSlot` en visibilité `Visible` (hit-test) ; `TextBox` reste HitTestInvisible.
- Les quatre widgets, `BP_DisplayInventorySlot` et `BP_InventoryDragOp` compilent sans erreur ni avertissement et sont sauvegardés. `BP_BaseFactory`, `BP_Extractor`, `BP_IO_Factory` non modifiés.

### Tester
1. PIE, ouvrir l'inventaire, glisser une pile sur un slot vide → déplacement ; sur une autre pile du même item → empilement ; sur un item différent → échange.
2. Avec plusieurs piles partielles, cliquer « Regrouper » → piles fusionnées.
3. Ouvrir une machine (WBP_BaseFactoryWidget) et y refaire un glisser-déposer dans sa grille (même inventaire joueur → `MoveSlot`).
4. Point de vigilance : vérifier que la sélection du TileView (clic) fonctionne toujours, `OnMouseButtonDown` renvoyant désormais la réponse de `Detect Drag If Pressed` (Handled).
