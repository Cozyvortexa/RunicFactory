# ADR-051 — Remboursement de démolition vers l'Inventory et récupération des stockages des machines

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : démolition (`ADR/demolition/`)
- **Tâches roadmap** : M08, M09
- **Complète** : ADR-039, ADR-048

## Contexte

- `BPC_GridPlacer.GiveOrDrop(Slot, Location)` (ADR-039/042) ajoutait d'abord l'item dans `HotBar_storage`, puis dans `Inventory`, puis dans une `BP_GroundCrate` réutilisée pendant la démolition (`DropCrateTemp`). Le GDD déclare la hotbar d'items obsolète : elle va être retirée. L'inventaire du joueur est `Inventory` (UInventoryComponent 9×3).
- `RefundBuilding(Target)` vide un belt, rend l'item DT_Items du bâtiment, puis vide chaque UInventoryComponent de l'acteur (GetComponentsByClass).
- ADR-048 a montré que les machines n'ont pas de UInventoryComponent : leurs stockages sont des variables `InventorySlot` (`BP_Extractor.InternalStorage`, `BP_IO_Factory.InputStorage` et `OutputStorage`, dont héritent fonderie, forge et scierie). Seul `BP_BasicStorage` a un composant. Le contenu des machines était donc perdu à la démolition.

## Décision

1. **GiveOrDrop** n'utilise plus `HotBar_storage`. Ordre : `Inventory` du joueur (si valide et s'il reste des items), puis la caisse au sol (créée au besoin, réutilisée via `DropCrateTemp`).
2. **RefundBuilding**, après la boucle sur les inventaires-composants (sortie `Completed`) :
   - `Cast To BP_IO_Factory` → si `InputStorage` est non vide (`NOT isEmpty AND number > 0`), `GiveOrDrop(InputStorage)` ; puis même chose pour `OutputStorage` ;
   - sinon `Cast To BP_Extractor` → si `InternalStorage` est non vide, `GiveOrDrop(InternalStorage)` ;
   - toutes les branches finissent sur le Return Node existant.
3. Les stockages des machines sont seulement **lus** (Get sur la cible castée). Aucune machine n'est modifiée. `GiveOrDrop` copie son entrée `Slot` dans `RefundSlotTemp` dès son premier nœud, et `AddItem` ne travaille que sur `RefundSlotTemp`. La variable de la machine n'est donc jamais écrite, sans copie supplémentaire côté appelant.

## Conséquences

- Les items démolis vont dans l'inventaire 9×3, plus dans la hotbar. Le retrait de la hotbar ne casse plus la démolition.
- Le contenu des extracteurs et des machines IO (fonderie, forge, scierie) est rendu au joueur, ou déposé dans la caisse au sol si l'inventaire est plein.
- Un acteur qui serait à la fois BP_IO_Factory et BP_Extractor n'est traité que comme BP_IO_Factory (cas inexistant aujourd'hui).
- Toute nouvelle machine avec un stockage en variable `InventorySlot` devra être ajoutée à RefundBuilding, ou passer à un UInventoryComponent (piste à étudier pour éviter de multiplier les casts).
- `BPC_GridPlacer` ne lit plus `HotBar_storage` nulle part. La variable reste déclarée dans BP_FirstPersonCharacter (hors périmètre).

## Réalisation

- `BPC_GridPlacer.GiveOrDrop` : suppression de `Get HotBar_storage`, de l'`AddItem` hotbar et du `Get RefundSlotTemp` qui l'alimentait. `Set RefundSlotTemp.then` est rebranché sur le Branch `number > 0 AND IsValid(Inventory)`.
- `BPC_GridPlacer.RefundBuilding` : 23 nœuds ajoutés (2 casts, 3 getters, 3 × [Break Inventory Slot, NOT, `> 0`, AND, Branch, GiveOrDrop]). La position de chaque GiveOrDrop vient du `Get Actor Location` de la cible déjà présent.
- Vérification HotBar : une recherche texte sur `/Game/Blueprint/Grid` ne trouvait plus de lecture de `HotBar_storage` hors de GiveOrDrop. Le seul reste était le message de `BeltClick` (« pas assez de tapis dans la hotbar »), corrigé en « dans l'inventaire ».
- Nœuds orphelins : aucun dans GiveOrDrop ni dans RefundBuilding après le nettoyage. Seul le Return Node d'origine reste non relié dans RefundBuilding, et il est conservé.
- Blueprint compilé (UpToDate, 0 erreur, 0 warning) et sauvegardé.
- À tester en jeu : démolir un extracteur et une fonderie chargés, avec l'inventaire vide puis avec l'inventaire plein (la caisse au sol doit apparaître).
