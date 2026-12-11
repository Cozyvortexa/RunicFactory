# ADR-060 — Item « None » après « Tout prendre » et dépôt depuis l'inventaire

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : machines (`ADR/machines-debits-et-stockage/`)
- **Tâches roadmap** : M09, M12
- **Corrige** : ADR-048, ADR-058

## Contexte

En jeu, après « Tout prendre » sur un extracteur (`BP_Extractor.TakeAllToInventory`, ADR-048/058), l'extracteur se met à produire un item « None × 1 ». Poussé sur le tapis, cet item bloque la fonderie, qui ne trouve aucune recette. Le bug n'apparaît que si « Tout prendre » a été utilisé.

Il fallait aussi une entrée publique dans `BP_IO_Factory` pour déposer un slot de l'inventaire du joueur dans l'entrée d'une machine. L'agent UI l'appellera depuis le glisser-déposer.

## Cause

Dans `TakeAllToInventory` (extracteur et `BP_IO_Factory`) et dans `TakeInputToInventory` (`BP_IO_Factory`), quand le slot tombe à 0 après `AddItem`, le slot était réécrit par un `Make Inventory Slot` dont la broche `item` n'était pas reliée. `item` reprenait donc les valeurs par défaut du struct (`ItemName = None`, `MaxStackSize = 1`). Ensuite, `IncrementeItem` (ExtractItem) ne fait qu'incrémenter `number` et mettre à jour `isEmpty`. Il ne renseigne jamais `item`. L'extracteur produisait donc des « None ».

## Décision

1. Quand un slot est vidé, on ne remet que `number = 0` et `isEmpty = true`. Le champ `item` d'origine est gardé.
2. Défense en profondeur :
   - **Extracteur** : avant chaque `IncrementeItem`, si `InternalStorage.item.ItemName == None`, on recharge `item` depuis `DT_Items` avec la ressource extraite (`Item name`), comme au BeginPlay.
   - **IO_Factory** : `TryStartCraft` sort tout de suite si l'`ItemName` de l'entrée vaut None. Aucun craft, aucune erreur.
3. Nouvelle fonction publique `BP_IO_Factory.DepositFromInventory(PlayerInventory : InventoryComponent, SlotIndex : int) -> Moved : int`.

## Réalisation

- `BP_Extractor.TakeAllToInventory`, `BP_IO_Factory.TakeAllToInventory` et `BP_IO_Factory.TakeInputToInventory` : la sortie `item` du `Break Inventory Slot` est désormais reliée à l'entrée `item` du `Make Inventory Slot` de remise à zéro. L'item d'origine est conservé, avec `number = 0` et `isEmpty = true`.
- Vérifié sans modification :
  - `PushItem` (extracteur) passe déjà par `Set members in Inventory Slot` (`number`, `isEmpty`) et garde `item`.
  - La consommation d'entrée dans `TryStartCraft` fait de même.
  - Aucun autre `Make Inventory Slot` ne réinitialise un slot dans les machines.
- `BP_Extractor` :
  - nouvelle fonction privée `EnsureStorageItem` : si `ItemName == None`, alors `Get Data Table Row (DT_Items, Item name)` puis `Set InternalStorage` (item rechargé, `number` et `isEmpty` conservés) ;
  - les deux chemins d'`ExtractItem` (avec mana et sans mana) appellent `EnsureStorageItem` avant `IncrementeItem`.
- `BP_IO_Factory.TryStartCraft` : une garde à l'entrée (`InputStorage.item.ItemName == None`) termine la fonction sans rien faire. Sinon, le `Switch on E_Machine_State` d'origine s'exécute.
- `BP_IO_Factory.DepositFromInventory` (publique), déroulé :
  1. `GetItemAt(SlotIndex)` sur l'inventaire du joueur.
  2. Acceptation si :
     - la lecture réussit ;
     - l'`ItemName` du joueur ne vaut pas None ;
     - l'entrée est vide (`isEmpty`, ou `number <= 0`) ou contient le même `ItemName` ;
     - `Moved > 0`.
  3. Calcul de `Moved = min(nombre du joueur, MaxStackSize − quantité actuelle de l'entrée)` (place disponible, logique d'ADR-058).
  4. `RemoveItemAt(SlotIndex, Moved)`. Si le retrait échoue, la fonction renvoie 0.
  5. `InputStorage = (item du joueur, ancienne quantité + Moved, isEmpty = false)`.
  6. `Set focus recipe`, puis `ValidRecipe?`, puis `TryStartCraft` (même enchaînement que l'événement `Get item`).
  7. Renvoie la quantité retirée (`outRemoved.number`), ou 0 en cas de refus.
- Compilés et sauvegardés sans erreur : `BP_Extractor`, `BP_IO_Factory`, `BP_Furnace`, `BP_Forge`, `BP_Sawmill`. `BP_BaseFactory` n'a pas été modifié.

Points à vérifier en jeu :
- Le retour de `DepositFromInventory` suppose que `outRemoved.number` de `RemoveItemAt` contient la quantité retirée. La quantité ajoutée à l'entrée, elle, utilise directement `Moved`.
- `DepositFromInventory` ne met pas à jour le widget lui-même. C'est à l'appelant de rafraîchir l'affichage.
- Les extracteurs déjà « contaminés » dans une sauvegarde se réparent seuls à la prochaine extraction, grâce à `EnsureStorageItem`.
