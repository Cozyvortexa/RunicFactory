# ADR-068 — Relance du craft après libération de la sortie (sortie pleine)

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-11
- **Fonctionnalité** : machines (`ADR/machines-forge-scierie/`)
- **Tâches roadmap** : M09, M10
- **Corrige** : ADR-058, ADR-067

## Contexte

Quand la sortie d'une machine (fonderie, forge, scierie — enfants de `BP_IO_Factory`) est pleine, le craft s'arrête (ADR-035/058). En jeu, vider la sortie via « Prendre la sortie » (`TakeAllToInventory`) ou par glisser-déposer vers l'inventaire (`TakeOutputToSlot`, ADR-067) ne relançait pas le craft : la machine restait bloquée jusqu'à… jamais.

## Cause

Deux défauts cumulés dans `BP_IO_Factory` :

1. **État « bloqué » terminal.** `TryStartCraft` commence par un `Switch on E_Machine_State` dont **seule** la sortie `NewEnumerator0` (inactif) est branchée. Quand la vérification de place en sortie échoue (même item que le résultat de la recette et `MaxStackSize >= nombre + OutputProduce`, équivalent `HasRoomFor`), la fonction met `MachineState = NewEnumerator2` (bloqué / sortie pleine). Ensuite, tout appel ultérieur à `TryStartCraft` (arrivée d'un item par le port via `Get item` → `Set focus recipe` → `TryStartCraft`, `ReceiveMana`, `DepositFromInventory`) tombe dans le `Switch` sur `NewEnumerator2`, non branché : **rien ne se passe**. Seul `Event StartCraft` (fin de timer) remet l'état à 0, or aucun timer ne tourne quand la machine est bloquée.
2. **Aucun appel de relance à la sortie.** `TakeAllToInventory`, `TakeOutputToSlot` et l'événement `Push Item` (sortie vers le port/belt) vident `OutputStorage` sans jamais appeler `TryStartCraft`.

## Décision

- Dans `TryStartCraft`, l'état **bloqué** (`NewEnumerator2`) est traité comme **inactif** : il ré-évalue les mêmes conditions (recette valide, entrée suffisante, place en sortie). S'il n'y a toujours pas de place, l'état repasse à bloqué ; sinon le craft démarre. L'état **en cours** (`NewEnumerator1`) reste non branché : un appel pendant un craft est sans effet (pas de double craft ni de double timer ; de plus le parent `BP_BaseFactory::TryStartCraft` fait `Clear and Invalidate Timer by Handle` avant `Set Timer by Event`).
- Appeler `TryStartCraft` à la fin de chaque opération qui libère de la place en sortie. La recette focalisée dépend de l'entrée, pas de la sortie : `Set focus recipe` n'est pas nécessaire ici (elle reste appelée sur l'arrivée d'items en entrée et dans `DepositFromInventory`).
- `TakeInputToInventory` / `TakeInputToSlot` ne libèrent pas la sortie et réduisent l'entrée : pas de relance ajoutée (un appel ne pourrait rien démarrer). `DepositFromInventory` appelait déjà `TryStartCraft` et bénéficie désormais du déblocage.

## Réalisation

Fichier modifié : `/Game/Blueprint/Factory/BP_IO_Factory` (compilé, sauvegardé, 0 erreur / 0 warning). `BP_Furnace`, `BP_Forge`, `BP_Sawmill` recompilés et sauvegardés.

- `TryStartCraft` : `Switch on E_Machine_State.NewEnumerator2` → `Branch` (même entrée que `NewEnumerator0`).
- `TakeAllToInventory` : les deux `Set OutputStorage` (vidage total / reste partiel) → nouveau nœud `TryStartCraft`.
- `TakeOutputToSlot` : les deux `Set OutputStorage` → `TryStartCraft` → `Return Node` (la sortie `Moved` reste branchée sur `AddItemToSlot.ReturnValue`). Le chemin « sortie vide » (retour anticipé, `Moved = 0`) n'appelle pas la relance.
- `EventGraph / Push Item` : après `Push Item to port` réussi → `Call Push New Item` → `TryStartCraft`.

Si aucun item n'a pu être transféré (inventaire plein), l'appel à `TryStartCraft` est inoffensif : la vérification de place échoue et l'état reste bloqué.

**Test en jeu à faire** : remplir la sortie de la fonderie jusqu'au blocage avec du minerai en entrée ; 1) « Prendre la sortie » → le craft reprend ; 2) re-bloquer, glisser la sortie vers un slot d'inventaire → reprend ; 3) brancher un belt sur le port de sortie d'une machine bloquée → la sortie se vide et le craft reprend ; 4) cliquer « Prendre la sortie » pendant un craft → la barre de progression ne redémarre pas et un seul lot est produit ; 5) entrée vide → aucun craft.
