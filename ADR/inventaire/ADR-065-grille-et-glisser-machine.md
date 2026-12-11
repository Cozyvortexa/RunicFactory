# ADR-065 — Grille d'inventaire en cases carrées et glisser-déposer depuis les cases machine

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-11
- **Fonctionnalité** : inventaire (`ADR/inventaire/`)
- **Tâches roadmap** : M06, M09
- **Corrige** : ADR-061, ADR-063

## Contexte
Retours du test en jeu :
1. Dans l'inventaire (I), on ne distingue pas les cases : il n'y a aucune séparation visible entre les lignes.
2. Glisser de la sortie de la fonderie vers l'inventaire ne marche pas.
3. Glisser depuis l'entrée de la fonderie ne démarre même pas.
Le glisser d'une case joueur vers l'entrée de la fonderie fonctionne (le craft se lance) et ne doit pas être cassé.

## Cause
- **Grille** : la TileView `Inventory_TileView` de `WBP_PlayerInventory` avait des entrées de 80×80, et la `Border` de `WBP_InventorySlot` faisait aussi 80×80 en (0,0). Les cases se touchaient donc sans aucun espace, et la grille de 9×3 cases ne tenait pas dans le panneau `Background` (760×330, TileView en taille Auto).
- **Entrée machine (3)** : dans `WBP_InventorySlot.OnDragDetected`, le drag n'est autorisé que si `IsValid(SlotData) OR (MachineRole == 2 AND IsValid(MachineRef))`. Les cases machine sont remplies par `Manual Fill`, qui ne renseigne jamais `SlotData` (il reste à None). Pour la case d'entrée (`MachineRole = 1`), la condition est donc toujours fausse : la fonction renvoie une opération nulle et le drag ne démarre pas. `OnDrop` n'avait pas non plus de branche pour `SourceRole = 1` (la sortie « 1 » du Switch sur SourceRole n'était pas reliée).
- **Sortie machine (2)** : côté widget, on a vérifié la chaîne. `WBP_IO_Factory.DisplayWidget` pose les rôles, `MachineRef` et `MachineWidget` après `Parent: DisplayWidget`. Dans `BP_IO_Factory`, `SetFactoryRef` est appelé avant `DisplayWidget`, donc `MachineRef` est valide. `InputSlot` et `OutputSlot` sont bien des `WBP_InventorySlot`, et la `Border` est en Visible. Le drag de rôle 2 passe la garde. `OnDrop` sur une case joueur (rôle 0, `SlotData` valide) gère bien `SourceRole = 2` et appelle `TakeAllToInventory`. Le défaut restant probable se trouve dans `BP_IO_Factory.TakeAllToInventory`, qui n'est pas modifiable ici : après `AddItem(OutputStorage)`, la fonction ne vide `OutputStorage` que si `OutputStorage.number <= 0`. Elle relit donc la valeur d'avant l'ajout et ignore le booléen renvoyé par `AddItem`. Si `AddItem` reçoit l'objet par valeur, la sortie n'est jamais vidée : l'objet est soit dupliqué, soit invisible selon le rafraîchissement.

## Décision
- Cases de taille fixe : entrée de TileView de 88×88, case visible de 80×80 décalée de 4 px, ce qui laisse 8 px entre deux cases.
- Le drag depuis une case machine est autorisé pour tout rôle ≥ 1 dont `MachineRef` est valide.
- Nouveau flux : entrée machine (rôle 1) vers case joueur, qui appelle `MachineRef.TakeInputToInventory(cible.OwnerInventory)`. Cette fonction existe dans `BP_IO_Factory` avec la signature `TakeInputToInventory(PlayerInventory: InventoryComponent)`.
- Pas de Print String de debug.
- La correction de `TakeAllToInventory` est à faire dans `BP_IO_Factory`, dans une tâche séparée : tester le retour de `AddItem`, puis vider `OutputStorage`.

## Réalisation
- `WBP_PlayerInventory` : `Inventory_TileView` passe de EntryWidth/EntryHeight 80 à **88**, et son slot de VerticalBox passe de Auto à **Fill**. `Background` passe de 760×330 à **840×380**, pour 9 × 88 = 792 px de large et 3 × 88 = 264 px de haut plus le titre. Le joueur de l'interface machine réutilise ce widget et cette TileView, d'où le même rendu (non vérifié en jeu).
- `WBP_InventorySlot` (Designer) : `Border` en (4,4) en 80×80, `imageSlot` en (9,9) en 70×70, `TextBox` décalé de +4/+4. La bordure n'a pas été éclaircie : sa couleur est pilotée par `FocusThisItem` et `UnfocusThisItem`.
- `WBP_InventorySlot.OnDragDetected` : le nœud `Equal (Integer) MachineRole == 2` est remplacé par `MachineRole >= 1` (`GreaterEqual_IntInt`, B = 1), relié à l'entrée A de l'`AND` (avec `IsValid(MachineRef)`). L'ancien nœud a été supprimé.
- `WBP_InventorySlot.OnDrop` : la sortie « 1 » du Switch sur `SourceRole` (branche cible rôle 0 avec `SlotData` valide) mène à `Branch(IsValid(SourceMachine))`, puis à `SourceMachine.TakeInputToInventory(SlotData.OwnerInventory)`, puis à la chaîne existante (cast du Payload, `MachineWidget.Update OutputSlot` et `Update InputSlot`). En cas d'échec, on passe par le Return à false.
- Compilés et sauvegardés : `WBP_InventorySlot` et `WBP_PlayerInventory`. `WBP_IO_Factory`, `WBP_BaseFactoryWidget`, `BP_InventoryDragOp`, `BP_IO_Factory`, `BP_Extractor` et le C++ n'ont pas été modifiés.

## Correctif complémentaire (2026-12-11)
- **Constat** : le bouton « Prendre la sortie » de `WBP_IOFactoryActions` (ADR-057) n'appelle pas une autre fonction. `OnClicked (TakeOutput_Button)` appelle lui aussi `FactoryRef.TakeAllToInventory(Inventory)`, puis `OwnerWidget.Update OutputSlot`. Les deux chemins (bouton et glisser) passent donc par la même fonction, et le correctif ci-dessous s'applique aux deux.
- **Cause** : dans `BP_IO_Factory.TakeAllToInventory`, `AddItem` (C++ `UInventoryComponent::AddItem(FInventorySlot&)`, qui renvoie un bool et laisse dans `ref.number` la quantité qui n'a pas pu entrer) recevait directement `OutputStorage`. Le test de vidage (`number <= 0`) relisait ensuite `OutputStorage` par un second `Get`, sans tenir compte du reste renvoyé dans le slot passé à `AddItem`. La branche « reste > 0 » (`else`) ne faisait rien. `TakeInputToInventory` avait exactement la même logique avec `InputStorage`.
- **Correctif** (dans `BP_IO_Factory`) :
  - Nouvelle variable `TransferSlot` (`InventorySlot`, catégorie `Internal`). Elle sert de copie de travail, car l'outil d'édition ne permet pas de créer une variable locale de fonction.
  - `TakeAllToInventory` : `Set TransferSlot = OutputStorage`, puis `AddItem(TransferSlot)`, puis `Break(TransferSlot).number` (le reste) `<= 0` :
    - alors : `OutputStorage = Make(item d'origine, number = 0, isEmpty = true)`. L'`item` est conservé (ADR-060).
    - sinon : `OutputStorage = TransferSlot`, c'est-à-dire le même item avec `number` égal au reste.
  - `TakeInputToInventory` : même logique, appliquée à `InputStorage`.
  - Ce qui n'est pas entré reste dans la machine, et ce qui est entré en sort : il n'y a ni duplication ni perte.
- Il reste deux nœuds `Get OutputStorage` / `Get InputStorage` qui ne sont plus reliés (anciennes entrées des `Break`). Ils sont inoffensifs, mais il faudra les supprimer dans l'éditeur.
- `BP_IO_Factory` a été compilé et sauvegardé sans erreur. `BP_Furnace`, `BP_Forge` et `BP_Sawmill` ont été recompilés et sauvegardés (0 erreur, 0 avertissement). Le correctif n'a pas été testé en jeu.
