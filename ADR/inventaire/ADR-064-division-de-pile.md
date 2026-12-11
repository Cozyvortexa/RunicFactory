# ADR-064 — Division d'une pile (SplitSlot, C++)

- **Statut** : C++ écrit, à compiler (éditeur fermé) ; liaison HUD à faire après compilation
- **Date** : 2026-12-11
- **Fonctionnalité** : inventaire (`ADR/inventaire/`)
- **Tâches roadmap** : M06
- **Complète** : ADR-015, ADR-059

## Contexte
Le développeur demande de pouvoir diviser une pile pour tester facilement le bouton Regrouper (StackAll) et, plus largement, pour gérer son inventaire. Il pensait la fonction déjà présente en C++. En fait, `UInventoryComponent` n'exposait que `MoveSlot`, `StackAll`, `RemoveItemAt`, `TransferSlot`, `FindOutputSlot`, `TakeOutput` et `GetItemAt`. Aucune ne permet de créer une seconde pile du même item. Côté Blueprint, `RemoveItemAt` + `AddItem` ne marche pas : `AddItem` remet les items dans la pile partielle d'origine.

## Décision
Ajouter en C++ une fonction `BlueprintCallable` :

```cpp
// Renvoie le slot qui a reçu les items, ou -1 si rien n'a été fait.
int32 SplitSlot(int32 from, int32 amount = -1, int32 to = -1);
```

- `amount <= 0` : la moitié de la pile, arrondie vers le bas (une pile de 1 ne se divise pas).
- `to = -1` : le premier slot vide (même ordre que `SearchEmptySlot`, ADR-055).
- `to` désigné :
  - **vide** : la nouvelle pile y est créée ;
  - **même item** : la pile y est complétée, sans dépasser `MaxStackSize` ;
  - **item différent, `to == from` ou index invalide** : refus (-1).
- Le registre interne (`itemRegister`, `EmptySlots`) est tenu à jour avec les helpers existants (`CreateStackInternal`, `SetSlotCount`), puis `OnInventoryChanged` est diffusé : les grilles se rafraîchissent seules (ADR-056).

Liaison au HUD, prévue après compilation :
- **clic droit** sur une case : diviser en deux vers le premier slot vide ;
- **Maj + glisser** : déposer la moitié de la pile sur la case cible (`SplitSlot(from, -1, cible)`) ;
- **glisser simple** : inchangé (`MoveSlot`).

## Conséquences
- Ajouter une `UFUNCTION` modifie la réflexion : Live Coding ne suffit pas. Il faut fermer l'éditeur, compiler le projet (Visual Studio / Rider, configuration Development Editor), puis rouvrir.
- Sans place libre, la division est refusée sans erreur.

## Réalisation
- `Source/RunicFactory/Public/Inventory.h` : déclaration de `SplitSlot`, avec commentaire.
- `Source/RunicFactory/Private/Inventory.cpp` : implémentation avant `CreateStackInternal`. L'encodage d'origine (Latin-1, CRLF) est conservé.
