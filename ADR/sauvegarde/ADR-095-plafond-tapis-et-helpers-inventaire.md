# ADR-095 — Plafond d'objets des tapis et helpers d'inventaire pour la sauvegarde

- **Statut** : implémenté (non compilé, non testé)
- **Date** : 2026-12-12
- **Fonctionnalité** : sauvegarde (`ADR/sauvegarde/`)
- **Tâches roadmap** : M25
- **Complète** : ADR-092, ADR-093

## Contexte
- ADR-092 : à la restauration, `ABeltConveyor::ApplySaveData_Implementation` réinsère les objets via `AddItemOnBelt`, qui refuse tout objet dès que `itemsOnBelt.Num() >= MaxItemNbrOnBelt`. Le Blueprint règle ce plafond après la création du tapis (défaut C++ : 1), donc les objets sauvegardés étaient perdus.
- ADR-093 : `BP_BasicStorage` (coffre, 27 slots) ne pouvait pas être sauvegardé en Blueprint (`GetSaveData` est const, pas de variable locale pour accumuler). Son inventaire est un composant C++ `UInventoryComponent` (`TArray<FInventorySlot>` privé, lecture via `GetInventorySlots()`, écriture via `AddItemToSlot` / `RemoveItemAt`). `BP_BaseFactory.TextToSlot` reconstruit un `FInventorySlot` depuis `DT_Items` (row struct native `FItemBase`) ; cette logique était dupliquée en Blueprint.

## Décision
1. Tapis : sauvegarder `MaxItemNbrOnBelt` (clé `MaxItems`) et le restaurer avant la réinsertion. Clé absente (ancienne sauvegarde) : le plafond devient au moins `ItemCount`. Le plafond courant n'est jamais abaissé.
2. Coffre : ajouter à `URunicSaveLibrary` des helpers statiques BlueprintCallable, qui produisent des valeurs texte simples utilisables dans la map de `GetSaveData`.
   - Format : `Item:Qté;Item:Qté;...`, une entrée par slot, dans l'ordre, entrée vide si le slot est vide (réutilise `SaveItemStack` / `LoadItemStack`).
   - Reconstruction d'un item depuis `DT_Items` (`/Game/Structure/Storage/DT_Items`) en C++ : `FindRow<FItemBase>` par nom de ligne, sinon recherche par champ `ItemName`. La struct complète est copiée (nom, stack, icône, type, mesh, classes) ; la quantité est bornée à `MaxStackSize`.

## Réalisation
- `ABeltConveyor.cpp` : `GetSaveData` écrit `MaxItems` ; `ApplySaveData` fait `MaxItemNbrOnBelt = Max3(courant, MaxItems sauvegardé (défaut : ItemCount), ItemCount)` juste avant la boucle de réinsertion. `ABeltConveyor.h` inchangé.
- `SaveSystem.h` : `#include "ItemBase.h"`, déclaration anticipée `UInventoryComponent`, et dans `URunicSaveLibrary` :
  - `static FString SaveInventoryToText(const UInventoryComponent* Inventory)`
  - `static void LoadInventoryFromText(UInventoryComponent* Inventory, const FString& Text)` (vide chaque slot via `RemoveItemAt`, puis `AddItemToSlot` à l'index)
  - `static FString SaveSlotsToText(const TArray<FInventorySlot>& Slots)`
  - `static void LoadSlotsFromText(const FString& Text, UPARAM(ref) TArray<FInventorySlot>& Slots)`
  - `static bool MakeSlotFromItemName(FName ItemName, int32 Count, FInventorySlot& OutSlot)`
- `SaveSystem.cpp` : includes `Engine/DataTable.h` et `Inventory.h`, implémentations en fin de fichier. Item inconnu ou `DT_Items` introuvable : slot laissé vide + warning `LogRunicSave`.
- Pas de nouvelle dépendance de module.

## Reste à faire
- Brancher dans `BP_BasicStorage` : `GetSaveData` -> `Add(Slots, SaveInventoryToText(Inventory))` ; `ApplySaveData` -> `LoadInventoryFromText(Inventory, FindValue(Values, Slots, ""))`. L'inventaire doit être initialisé (BeginPlay du composant) avant `ApplySaveData`.
- Compiler et tester : tapis avec plafond > 1 (sauvegarde récente et ancienne sans `MaxItems`), coffre avec piles partielles et slots vides.
- Remplacer `SlotToText` / `TextToSlot` de `BP_BaseFactory` par `SaveItemStack` + `MakeSlotFromItemName` (suppression de la duplication, ADR-093).
- Vérifier que le nom de ligne de `DT_Items` correspond à `ItemName` (sinon la recherche par champ, plus lente, est utilisée).
- Un nom d'item contenant `:` ou `;` casserait le format.
