# ADR-067 — Reprise depuis une machine vers la case visée (AddItemToSlot, C++)

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-11
- **Fonctionnalité** : inventaire (`ADR/inventaire/`)
- **Tâches roadmap** : M06, M09
- **Complète** : ADR-065, ADR-066

## Contexte
Test en jeu de l'ADR-066 :
- **Fonctionne** : glisser les cases d'entrée et de sortie de la fonderie vers l'inventaire.
- **Problème** : la case visée est ignorée.

`TakeAllToInventory` et `TakeInputToInventory` (BP_IO_Factory) passent par `UInventoryComponent::AddItem`. Cette fonction remplit d'abord les piles partielles, puis le premier slot vide. Le C++ n'offrait aucun moyen d'ajouter dans un slot précis.

## Décision
Ajouter en C++ une fonction `BlueprintCallable` :

```cpp
int32 AddItemToSlot(UPARAM(ref) FInventorySlot& item, int32 index);
```

- **Slot `index` vide** : une pile y est créée, d'au plus `MaxStackSize` items.
- **Même item dans le slot** : la pile est complétée jusqu'à `MaxStackSize`.
- **Item différent, index invalide, item None ou quantité ≤ 0** : rien n'est fait, la fonction renvoie 0.
- `item.number` reçoit le reste, comme pour `AddItem`, et la fonction renvoie la quantité ajoutée. Le registre et `EmptySlots` sont tenus à jour, puis `OnInventoryChanged` est diffusé.

Côté Blueprint, après compilation, sur le modèle de `TakeAllToInventory` et `TakeInputToInventory` :
- ajouter dans BP_IO_Factory `TakeOutputToSlot(PlayerInventory, TargetIndex)` et `TakeInputToSlot(PlayerInventory, TargetIndex)` ;
- elles copient le slot de la machine et appellent `AddItemToSlot`, puis laissent le reste dans la machine en gardant l'item (ADR-060) ;
- `HandleDrop` (WBP_InventorySlot) les appelle avec le `SlotIndex` de la case cible.

Le reste qui ne rentre pas dans la case visée reste dans la machine : le joueur a choisi une case, on respecte ce choix. Les boutons « Prendre la sortie » et « Tout prendre » gardent le remplissage automatique.

## Conséquences
- Nouvelle `UFUNCTION` : il faut fermer l'éditeur, recompiler et rouvrir.
- Un dépôt sur une case occupée par un autre item ne fait rien, sans erreur.

## Réalisation
- `Source/RunicFactory/Public/Inventory.h` : déclaration de `AddItemToSlot`.
- `Source/RunicFactory/Private/Inventory.cpp` : implémentation avant `CreateStackInternal`. L'encodage Latin-1 et les fins de ligne CRLF sont conservés.

## Réalisation Blueprint (2026-12-11)
`AddItemToSlot` est bien compilée : elle apparaît dans la recherche de nœuds (« Add Item to Slot » sur InventoryComponent).

**BP_IO_Factory** : deux fonctions publiques ont été ajoutées, `TakeOutputToSlot(PlayerInventory : InventoryComponent, TargetIndex : int) -> Moved : int` et `TakeInputToSlot(...)`, sur la même signature. Elles suivent le modèle de `TakeAllToInventory` et `TakeInputToInventory` :
1. `TransferSlot` ← `OutputStorage` (ou `InputStorage`).
2. Si `isEmpty` OU `number ≤ 0` → retour `Moved = 0`.
3. Sinon, `PlayerInventory.AddItemToSlot(TransferSlot, TargetIndex)`. Le reste est lu dans `TransferSlot.number`.
4. Si le reste est ≤ 0, le slot machine devient `Make(item conservé, number = 0, isEmpty = true)` (ADR-060). Sinon, le slot machine prend la valeur de `TransferSlot` (`number` = reste).
5. Retour : `Moved` = valeur renvoyée par `AddItemToSlot`.

`TakeInputToInventory` n'a aucun effet sur le craft après le transfert, donc `TakeInputToSlot` n'en a pas non plus.

**WBP_InventorySlot.HandleDrop** :
- SourceRole 1 → `SourceMachine.TakeInputToSlot(SlotData.OwnerInventory, SlotData.SlotIndex)`.
- SourceRole 2 → `SourceMachine.TakeOutputToSlot(...)`, avec les mêmes arguments.

Les anciens appels `TakeInputToInventory` et `TakeAllToInventory` de HandleDrop ont été supprimés. La suite ne change pas : `MachineWidget.Update OutputSlot` puis `Update InputSlot`. Les autres branches ne sont pas modifiées : déplacement, Maj+split et dépôt vers l'entrée machine.

Les boutons « Prendre la sortie » et « Tout prendre » (WBP_IOFactoryActions) appellent toujours `TakeAllToInventory` et `TakeInputToInventory` (remplissage automatique).

BP_IO_Factory, WBP_InventorySlot, BP_Furnace, BP_Forge et BP_Sawmill ont été compilés (0 erreur, 0 avertissement) et sauvegardés.

**À tester en jeu** :
- dépôt sur une case vide ;
- dépôt sur une case contenant le même item, en partie remplie : le reste doit rester dans la machine ;
- dépôt sur une case contenant un autre item : rien ne doit se passer ;
- entrée et sortie ;
- boutons, qui doivent toujours utiliser le remplissage automatique.
