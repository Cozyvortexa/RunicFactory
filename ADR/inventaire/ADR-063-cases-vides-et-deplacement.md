# ADR-063 — Fond des cases vides et déplacement dans l'inventaire

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-11
- **Fonctionnalité** : inventaire (`ADR/inventaire/`)
- **Tâches roadmap** : M06
- **Corrige** : ADR-061

## Contexte
Après l'ADR-061, le test en jeu (inventaire `I`) montre deux défauts :
1. On ne peut pas déplacer une pile vers une autre case de l'inventaire du joueur. L'échec est silencieux et rien n'apparaît dans le log.
2. Les cases vides ne sont plus visibles : seules les cases remplies s'affichent (icône et quantité), sans fond. C'est une régression.

Le glisser-déposer de l'inventaire vers l'entrée de la fonderie (`DepositFromInventory`, MachineRole=1) fonctionne toujours.

## Cause
Constaté en inspectant `/Game/Widgets/WBP_InventorySlot` (designer et graphes) :

- **Designer** : la racine `CanvasPanel_364` est en `SelfHitTestInvisible`. Elle contient `Border` (fond 80×80, `Visible`), `imageSlot` (Border 70×70 de l'icône, `Visible`) et `TextBox` (`HitTestInvisible`). Aucun widget n'est Hidden ou Collapsed, et l'opacité de rendu vaut 1 partout. Les cases vides restent donc hit-testables.
- **Cause certaine du bug 2 (cases invisibles)** : deux couleurs transparentes s'ajoutent sur une case vide.
  - `UnfocusThisItem` appelle `Set Brush Color(Border)` avec **`Linear Color Transparent`** (alpha 0). Cette fonction est appelée sur chaque case non focalisée depuis `On List Item Object Set`.
  - `UpdateIconOpacity`, ajouté par l'ADR-061, met `imageSlot` à **(0,0,0,0)** quand `Icone` n'est pas valide. Avant, un `imageSlot` sans texture dessinait un carré teinté, et c'était ce carré qui servait de fond visible aux cases vides.
  - Résultat : une case vide ne dessine plus rien.
- **Bug 1 (déplacement)** : aucune erreur de câblage trouvée.
  - La branche `OnDrop` pour MachineRole=0 est correcte : `IsValid(SlotData)`, puis `SourceRole == 0`, puis `IsValid(SourceInventory)`, puis `SourceInventory == SlotData.OwnerInventory`, puis `MoveSlot(SourceIndex, SlotData.SlotIndex)`. Le nœud de retour renvoie `true`.
  - `WBP_PlayerInventory.RefreshInventory` crée bien un `BP_DisplayInventorySlot` pour **chaque** entrée de `GetInventorySlots`, cases vides comprises. Chaque objet reçoit `SlotIndex` (index de la boucle) et `OwnerInventory`.
  - `OnDragDetected` remplit correctement `SourceIndex`, `SourceInventory` et `SourceRole`.
  - **Cause supposée, non prouvée** : comme les cases vides étaient invisibles, le joueur n'avait pas de cible visible pour lâcher la pile. Le dépôt tombait alors à côté d'une case et était ignoré sans message. Autre facteur possible : le visuel de drag (un `WBP_InventorySlot` avec un `Border` `Visible`) n'était pas explicitement exclu du hit test.

## Décision
- Donner aux cases un fond sombre semi-opaque, visible et hit-testable, au lieu de la couleur transparente. Le fond reste porté par `Border`, et l'icône (`imageSlot`) peut rester transparente quand la case est vide.
- Rendre le visuel de drag explicitement `HitTestInvisible`, pour qu'il ne puisse jamais intercepter le drop.
- Ne toucher ni au C++, ni à `BP_IO_Factory` / `BP_Extractor`, ni à la logique `OnDrop` (le dépôt vers la fonderie reste inchangé).

## Réalisation
`/Game/Widgets/WBP_InventorySlot`, compilé sans erreur et sauvegardé :
- **EventGraph / `UnfocusThisItem`** : l'entrée `InBrushColor` du `Set Brush Color(Border)` reçoit maintenant un nœud `Make Color (R=0.02, G=0.02, B=0.03, A=0.75)` à la place de `Linear Color Transparent`. Le nœud `Linear Color Transparent`, désormais orphelin, est encore dans le graphe et peut être supprimé. Une case focalisée garde `BorderColor` (blanc, alpha 0,43).
- **`OnDragDetected`** : un nœud `Set Visibility(HitTestInvisible)` est inséré entre `Create Widget` (visuel de drag) et `Construct Object from Class (BP_InventoryDragOp)`.
- Aucune modification de `WBP_PlayerInventory`, `BP_InventoryDragOp`, `BP_DisplayInventorySlot` ou `WBP_IO_Factory`.

À tester en jeu :
1. Ouvrir l'inventaire (`I`) : les 27 cases doivent apparaître avec un fond sombre, y compris les cases vides.
2. Glisser une pile sur une case vide : elle doit s'y déplacer.
3. Glisser une pile sur une pile du même item : les deux doivent s'empiler.
4. Glisser de l'inventaire vers l'entrée de la fonderie : non-régression.
5. Glisser depuis la sortie de la fonderie vers l'inventaire : non-régression.

Si le déplacement échoue encore (étape 2), ajouter un `Print String` juste avant `MoveSlot` dans `OnDrop` pour savoir si `OnDrop` est appelé sur la case cible.
