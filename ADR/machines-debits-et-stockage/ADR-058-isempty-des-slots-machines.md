# ADR-058 — Cohérence de `isEmpty` dans les slots de stockage des machines

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : machines (`ADR/machines-debits-et-stockage/`)
- **Tâches roadmap** : M09, M12
- **Corrige** : ADR-048, ADR-051, ADR-057

## Contexte

Les stockages des machines (`InternalStorage` de `BP_Extractor`, `InputStorage` / `OutputStorage` de `BP_IO_Factory` et de ses enfants `BP_Furnace`, `BP_Forge`, `BP_Sawmill`) sont des `FInventorySlot` (`item`, `number`, `isEmpty`). Plusieurs consommateurs se fient à `isEmpty` :

- `UInventoryComponent::AddItem` (C++) refuse un slot dont `isEmpty` est vrai, dont `number <= 0` ou dont `item.MaxStackSize <= 0` ; il est appelé par les `Take*ToInventory` (ADR-048) ;
- `BPC_GridPlacer.RefundBuilding` (ADR-051) ne rend le contenu que si `NOT isEmpty AND number > 0` ;
- `Push Item to port` (BP_BaseFactory) ne pousse que si `NOT isEmpty` ;
- `CreateItem`, `Get Item from port` et `TryStartCraft` testent `isEmpty` pour décider s'il faut (re)poser l'item ou incrémenter.

L'interface de l'extracteur affichait « Vide » alors qu'il contenait des ressources ; ADR-057 l'a contourné en testant `number`.

## Cause

Inventaire de toutes les écritures des slots machines :

| Endroit | Écriture | `isEmpty` avant correction |
|---|---|---|
| `BP_Extractor` BeginPlay | `Make InventorySlot` (item = ligne DT_Items, number 0, isEmpty vrai) | correct |
| `BP_BaseFactory.IncrementeItem` | `number += Value` | **jamais écrit** |
| `BP_Extractor` événement `PushItem` | `number -= 1` après `TryPushItem` réussi | **jamais écrit** |
| `BP_IO_Factory.TryStartCraft` | `InputStorage.number -= InputNeed` | **jamais écrit** |
| `BP_BaseFactory.CreateItem` (fin de craft) | slot vide : item + Quantity + isEmpty faux ; sinon même item → `IncrementeItem` | correct (via IncrementeItem) |
| `BP_BaseFactory.Get Item from port` (pull) | slot vide : item + number 1 + isEmpty faux ; sinon même item → `IncrementeItem` | correct (via IncrementeItem) |
| `BP_BaseFactory.Push Item to port` | `number -= 1`, isEmpty = (number == 0) | correct |
| `Take*ToInventory` (Extractor, IO_Factory) | `Make InventorySlot` (ADR-048) | correct |

Cas extracteur : l'`InternalStorage` démarre avec `isEmpty = vrai`, puis seul `IncrementeItem` y écrit pendant la production. `isEmpty` restait donc vrai pour toujours : interface « Vide », `AddItem` refusait le slot (TakeAllToInventory échouait), la démolition ne rendait rien. Inversement, `PushItem` ne remettait jamais `isEmpty` à vrai quand le stock tombait à 0, et `TryStartCraft` laissait une entrée vidée marquée non vide.

## Décision

Règle unique : partout où `number` change, `isEmpty = (number <= 0)`.

Plutôt que d'ajouter une fonction utilitaire `SetSlotCount` (qui aurait demandé de rebrancher chaque appelant), on corrige les trois nœuds `Set members in InventorySlot` fautifs en exposant leur broche `isEmpty` et en la branchant sur `LessEqual_IntInt(nouveauNombre, 0)`. Les conditions de branche existantes (craft, pull, push) sont inchangées ; celles qui testent `isEmpty` deviennent simplement justes.

Le champ `item` n'est pas touché par `IncrementeItem` : il est déjà renseigné en amont (BeginPlay de l'extracteur depuis `DT_Items`, `CreateItem` / `Get Item from port` sur slot vide), et il est conservé quand le slot retombe à 0. `MaxStackSize` est donc valide quand `AddItem` est appelé.

## Réalisation

- `BP_BaseFactory.IncrementeItem` : `Set members in InventorySlot` expose `isEmpty`, alimenté par `(number + Value) <= 0` (nœud `LessEqual_IntInt` branché sur le résultat de l'addition).
- `BP_Extractor` EventGraph, événement `PushItem` : `Set members in InventorySlot` expose `isEmpty`, alimenté par `(number - 1) <= 0`.
- `BP_IO_Factory.TryStartCraft` : `Set members in InventorySlot` (consommation de l'entrée) expose `isEmpty`, alimenté par `(number - InputNeed) <= 0`.
- Pas de changement pour `CreateItem`, `Get Item from port`, `Push Item to port`, les `Take*ToInventory` : ces graphes étaient déjà cohérents.
- `BP_BaseFactory`, `BP_Extractor`, `BP_IO_Factory`, puis `BP_Furnace`, `BP_Forge`, `BP_Sawmill` sont recompilés (0 erreur, 0 avertissement) et sauvegardés.

Chaîne extracteur vérifiée en lisant les graphes : BeginPlay (item renseigné depuis DT_Items, 0, vide) → `ExtractItem` → `IncrementeItem` (+1 si `MaxStackSize > number+1`, isEmpty faux) → `PushItem` (`number > 0` → `TryPushItem` sur le port de sortie → -1, isEmpty vrai à 0).

Points restants :

- Le contournement d'ADR-057 (test sur `number` dans l'interface de l'extracteur) peut rester : il est désormais équivalent.
- Non testé en jeu : il faut vérifier TakeAllToInventory sur l'extracteur et la démolition d'un extracteur plein.

## Complément : pile pleine

**Défaut.** `IncrementeItem` testait `MaxStackSize > number + Value`. Ce test strict plafonnait la pile à MaxStackSize − 1, et un refus ne laissait aucune trace. Dans `Get Item from port`, `RemoveLastItem` était appelé sur le port après `IncrementeItem` sans vérifier que l'ajout avait eu lieu : avec une machine pleine, l'item était retiré du tapis puis perdu. Dans `BP_Extractor.ExtractItem`, `ConsumeMana` (ADR-023) passait avant `IncrementeItem` : un extracteur plein brûlait du mana sans rien produire.

**Décision.** La pile est pleine à `MaxStackSize` : la règle devient `number + Value <= MaxStackSize`. On vérifie la place avant toute action qu'on ne peut pas annuler (retrait du port, consommation de mana).

Je n'ai pas ajouté de sortie `bAdded` à `IncrementeItem`. L'outil d'édition ne sait pas modifier la signature d'une fonction existante. Une copie `IncrementeItemChecked` aurait demandé un paramètre `InventorySlot` passé par référence, que l'outil ne sait pas déclarer non plus. J'ai donc créé une fonction pure, `BP_BaseFactory.HasRoomFor(Slot: InventorySlot, Value: int) -> bHasRoom`, qui renvoie `number + Value <= item.MaxStackSize`. Les appelants la testent avant d'agir. Comme `IncrementeItem` applique la même règle, un appel précédé d'un `HasRoomFor` vrai réussit forcément.

**Réalisation.**

- `BP_BaseFactory.IncrementeItem` : la condition de la branche est maintenant `GreaterEqual_IntInt(MaxStackSize, number + Value)`. L'ancien nœud `integer > integer` est débranché mais reste dans le graphe.
- `BP_BaseFactory.HasRoomFor` : nouvelle fonction pure (Break InventorySlot → Break ItemBase → `number + Value <= MaxStackSize`).
- `BP_BaseFactory.Get Item from port` : quand le slot contient déjà le même item, une branche `HasRoomFor(TargetStorage, 1)` passe avant `IncrementeItem`. S'il y a de la place : `IncrementeItem` → `RemoveLastItem` → succès. Sinon : retour `Sucess = false`, sans `RemoveLastItem`. L'item reste sur le tapis, qui se bloque. `TryPullItem` ne fait que lire l'item du port (c'est `RemoveLastItem` qui le retire), donc la place est bien testée avant le retrait. Le chemin « slot vide » (item + 1) ne change pas.
- `BP_Extractor.ExtractItem` : une branche `HasRoomFor(InternalStorage, 1)` passe en tête, avant le test `bRequiresMana` et `ConsumeMana`. Un extracteur plein ne consomme plus de mana et ne fait rien.
- `BP_IO_Factory.TryStartCraft` : le test de place sur la sortie passe de `MaxStackSize > number + OutputProduce` à `MaxStackSize >= number + OutputProduce`, pour rester cohérent avec `CreateItem` / `IncrementeItem`. Les autres conditions ne changent pas.
- `CreateItem` (fin de craft) n'a pas besoin de test supplémentaire : `TryStartCraft` a déjà vérifié la place en sortie avant de consommer l'entrée et le mana.
- `BP_BaseFactory`, `BP_Extractor`, `BP_IO_Factory`, `BP_Furnace`, `BP_Forge` et `BP_Sawmill` sont recompilés (0 erreur, 0 avertissement) et sauvegardés.

**À tester en jeu.** Un tapis qui alimente un four plein doit se bloquer sans perte d'item. Un extracteur plein (avec mana) doit garder son mana. La pile doit monter jusqu'à `MaxStackSize` exactement.
