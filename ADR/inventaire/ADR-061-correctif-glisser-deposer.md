# ADR-061 — Correctif du glisser-déposer d'inventaire (dépôt, slots machine, erreurs Accessed None)

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : inventaire (`ADR/inventaire/`)
- **Tâches roadmap** : M06, M09
- **Corrige** : ADR-059

## Contexte

L'ADR-059 a ajouté le glisser-déposer sur `WBP_InventorySlot` (OnMouseButtonDown → Detect Drag If Pressed, OnDragDetected → `BP_InventoryDragOp`, OnDrop → MoveSlot / TransferSlot). Le développeur a testé et rapporte deux problèmes :

1. Dans l'inventaire du joueur (touche I), le glisser fonctionne mais **pas le dépôt**.
2. Sur la fonderie (`WBP_IO_Factory`), le glisser-déposer produit des erreurs :
   `Accessed None trying to read (real) property SlotData in WBP_InventorySlot_C` (Set SourceIndex / Set SourceInventory dans OnDragDetected ×7, Branch / TransferSlot dans OnDrop).

## Cause

- **Erreurs Accessed None** : `InputSlot` et `OutputSlot` de `WBP_IO_Factory` sont des `WBP_InventorySlot` remplis par `Manual Fill`, pas par une TileView. `OnListItemObjectSet` n'est jamais appelé : `SlotData` reste à None, et OnDragDetected / OnDrop lisaient `SlotData.SlotIndex` et `SlotData.OwnerInventory` sans vérifier.
- **Dépôt sans effet dans la TileView** : OnDragDetected passait `DefaultDragVisual = self`. UMG retire alors le widget de la case de son parent (l'entrée de la TileView) pour l'afficher dans le décorateur de drag : la case d'origine disparaît et la liste se retrouve avec une entrée détachée. C'est la cause retenue (piste a). La visibilité a été vérifiée : la racine `CanvasPanel` est en SelfHitTestInvisible, `Border` et `imageSlot` sont en Visible, `TextBox` en HitTestInvisible. Les cases reçoivent donc bien le drop (piste b écartée). OnDrop renvoyait déjà `true` (piste d écartée).
- Aucun chemin n'existait pour les échanges avec la machine (entrée / sortie).

## Décision

1. **Gardes** : OnDragDetected ne crée d'opération que si `IsValid(SlotData)` ou si la case est une sortie machine (`MachineRole == 2` et `MachineRef` valide). Sinon la fonction renvoie une opération None. Chaque branche d'OnDrop vérifie ses références (SlotData, SourceInventory, SourceMachine, MachineRef, MachineWidget) ; dans tous les autres cas, OnDrop renvoie `false`.
2. **Visuel de drag neuf** : on crée un nouveau `WBP_InventorySlot` (Create Widget, Owning Player = Get Owning Player) qui sert de `DefaultDragVisual`. Il est rempli avec Set Brush from Texture (imageSlot), UpdateIconOpacity et SetQuantityText à partir de `SlotData`. `Payload` reste la case source (self), ce qui permet au dépôt de retrouver son `MachineWidget`.
3. **Rôle des cases** : on ajoute à `WBP_InventorySlot` les variables `MachineRole` (int : 0 = aucun, 1 = entrée machine, 2 = sortie machine), `MachineRef` (BP_IO_Factory) et `MachineWidget` (WBP_IO_Factory, utilisée pour le rafraîchissement). `WBP_IO_Factory` les renseigne dans **DisplayWidget**, juste après `Parent: DisplayWidget`, une fois `IO_FactoryRef` défini, et non au Construct (ADR-050).
4. **Opération de drag** : on ajoute à `BP_InventoryDragOp` les variables `SourceRole` (int) et `SourceMachine` (BP_IO_Factory).
5. **Règles de dépôt** (OnDrop, Switch on Int sur le `MachineRole` de la case cible) :
   - **cible joueur (0)**, `SlotData` valide, Switch sur `SourceRole` :
     - source joueur (0), `SourceInventory` valide : même inventaire → `MoveSlot(SourceIndex, SlotData.SlotIndex)`, sinon `TransferSlot(SourceIndex, cible, -1)` ;
     - source sortie machine (2), `SourceMachine` valide : `SourceMachine.TakeAllToInventory(SlotData.OwnerInventory)`, puis rafraîchissement du widget machine (Update OutputSlot + Update InputSlot) via `Payload` → `MachineWidget` ;
   - **cible entrée machine (1)**, `SourceInventory` et `MachineRef` valides : `MachineRef.DepositFromInventory(SourceInventory, SourceIndex)` (fonction ajoutée par l'autre agent dans BP_IO_Factory), puis Update InputSlot + Update OutputSlot sur `MachineWidget` ;
   - tout autre cas (cible sortie machine, cast raté, référence invalide) → `false`.
   Les listes du joueur se rafraîchissent déjà sur OnInventoryChanged (ADR-056).

## Réalisation

- `/Game/Widgets/BP_InventoryDragOp` : variables `SourceRole` (int, 0) et `SourceMachine` (BP_IO_Factory_C).
- `/Game/Widgets/WBP_InventorySlot` :
  - variables `MachineRole` (int, 0), `MachineRef` (BP_IO_Factory_C), `MachineWidget` (WBP_IO_Factory_C) ;
  - **OnDragDetected** reconstruit : Branch(`IsValid(SlotData) OR (MachineRole == 2 AND IsValid(MachineRef))`). Branche false : Return Node sans opération. Branche true : Create Widget → Construct Object `BP_InventoryDragOp` (DefaultDragVisual = nouveau widget, Payload = self) → Set SourceRole / SourceMachine → si SlotData valide : Set SourceIndex / SourceInventory, puis remplissage du visuel → Return ;
  - **OnDrop** : CastFailed → Return false ; Switch on Int (MachineRole) avec les règles ci-dessus. Le Branch Equal → MoveSlot / TransferSlot existant est conservé et n'est atteint qu'avec un SourceInventory valide.
- `/Game/Widgets/Factory/WBP_IO_Factory` (EventGraph, DisplayWidget) : après `Parent: DisplayWidget`, on écrit InputSlot (`MachineRole = 1`, `MachineRef = IO_FactoryRef`, `MachineWidget = self`) puis OutputSlot (`MachineRole = 2`, même refs), avant le Branch existant (ActionsPanel).
- `BP_IO_Factory` n'a pas été modifié (seulement lu). `DepositFromInventory(PlayerInventory, SlotIndex) -> Moved` y était présent lors du branchement.
- `WBP_BaseFactoryWidget`, `WBP_PlayerInventory` et `BP_DisplayInventorySlot` n'ont pas été modifiés.
- Tous les blueprints touchés compilent sans erreur ni avertissement et sont sauvegardés.

**Limites connues** : quand le drag part de la sortie machine, le visuel est une case vide, car SlotData n'existe pas sur les slots machine. On ne peut pas glisser depuis la case d'entrée machine (non demandé ; `TakeInputToInventory` reste accessible par les boutons). Un dépôt sur la case de sortie est refusé.

**Test** : PIE → touche I → glisser une pile sur une autre case : elle doit se déplacer ou fusionner, la case d'origine reste visible et le log ne contient aucun Accessed None. Ouvrir la fonderie → glisser une case de la grille joueur sur la case d'entrée : l'item passe dans la machine et l'entrée se met à jour. Glisser la case de sortie sur une case joueur : tout le contenu passe dans l'inventaire. Glisser depuis l'entrée ou sur la sortie : rien ne se passe et le log ne contient aucune erreur.
