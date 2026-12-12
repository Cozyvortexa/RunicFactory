# ADR-087 — Coût en ressources et catégories de construction (données) et rafraîchissement du menu B

- **Statut** : implémenté (non testé en jeu) — partiel : voir « Reste à faire »
- **Date** : 2026-12-12
- **Fonctionnalité** : construction
- **Tâches roadmap** : M07

## Contexte
Le menu de construction (ADR-047, 052) liste une ligne par bâtiment de `DT_Items` ; le coût est l'objet-bâtiment lui-même, retiré de `Inventory` à la pose (ADR-009, 047). Trois restes : (1) pas de coût en ressources, (2) pas de catégories, (3) quantités figées tant que le menu est ouvert.

La row struct de `DT_Items` est native (`/Script/RunicFactory.ItemBase` : ItemName, MaxStackSize, Icone, ItemType, mesh, EquipmentActorClass, BuildingActorClass, BuildingHologramMesh). Aucun champ n'est exploitable pour un coût ou une catégorie, et la modifier demande du C++ (interdit ici). Contraintes de la tâche : `BP_FirstPersonCharacter` ne doit pas être modifié ; or la consommation du coût à la pose (`GetBuildSlotIndex`, `RemoveItemAt`, ADR-047) s'y trouve. `BPC_GridPlacer.RefundBuilding` (remboursement, ADR-036/051/062) n'a pas été modifié non plus (voir plus bas).

## Décision
- Ne pas toucher à `ItemBase`. Ajouter une table de données séparée, clé = nom de ligne de `DT_Items` (= `ItemName`) : `DT_BuildCosts`, row struct Blueprint `S_BuildCost` (`Category` : Name, `CostItems` : Array de Name, `CostAmounts` : Array d'Int, indices parallèles). Une seule table porte coût et catégorie (plus simple que deux tables).
- Catégories : Transport, Production, Stockage, Mana.
- Un bâtiment absent de `DT_BuildCosts` garde le comportement actuel (le bâtiment lui-même est le coût).
- Rafraîchir les quantités et l'état grisé du menu avec un timer de 0,5 s, en place (sans recréer les entrées, pour ne pas perdre un clic).
- Ne pas afficher ni appliquer le coût en ressources dans le menu tant que la pose et la démolition ne le gèrent pas : afficher un coût non prélevé, ou griser selon des ressources alors que la pose retire l'objet-bâtiment, serait incohérent (et le remboursement de ressources en plus de l'objet permettrait de dupliquer). Le menu garde donc la règle « grisé si l'objet-bâtiment n'est pas en stock ».

## Réalisation
Assets créés (sauvegardés) :
- `/Game/Structure/Storage/S_BuildCost`
- `/Game/Structure/Storage/DT_BuildCosts` (9 lignes, relue)

Coûts et catégories (valeurs initiales d'équilibrage, ressources existantes de `DT_Items`) :

| Bâtiment (ligne) | Catégorie | Coût |
|---|---|---|
| Belt | Transport | IronPlate × 1 |
| Storage | Stockage | Plank × 5 |
| Extractor | Production | Stone × 5, Plank × 3 |
| ManualFurnace | Production | Stone × 10 |
| ManualForge | Production | Stone × 10, Wood × 5 |
| ManualSawmill | Production | Wood × 8, IronIngot × 2 |
| FortuneGenerator | Mana | Wood × 5, Stone × 5 |
| ManaPylon | Mana | CopperIngot × 2, Stone × 3 |
| ManaGenerator | Mana | CopperCoil × 4, Gear × 2, CutStone × 5 |

`/Game/Widgets/Build/WBP_BuildMenu` (compilé sans erreur, sauvegardé) : nouvel événement `RefreshCounts` (EntryList.GetAllChildren → ForEach → cast `WBP_BuildMenuEntry` → `ItemData.ItemName` → `GetOwnedItemCount` du pion → `CountText` « × N » + `SetIsEnabled(N > 0)`). `Event Construct` démarre maintenant `K2_SetTimer("RefreshCounts", 0,5 s, boucle)` avant le cast existant. La construction initiale des entrées est inchangée.

Non modifiés : `BP_FirstPersonCharacter`, `BPC_GridPlacer`, `DT_Items`, `WBP_BuildMenuEntry`, tout C++.

## Reste à faire
1. **Consommation du coût à la pose** (dans `BP_FirstPersonCharacter`, chaîne de pose ADR-047) : si `DT_BuildCosts` contient la ligne de `BuildItemName`, vérifier `GetOwnedItemCount(CostItems[i]) >= CostAmounts[i]` pour tout i, puis retirer ces ressources de `Inventory` après `ConfirmPlacement` ; sinon comportement actuel (objet-bâtiment). Le cas Belt (coût par segment, `LastPlacementCost`) est à multiplier.
2. **Menu** : afficher « Bois × 5 » sur chaque ligne (lecture de `DT_BuildCosts`) et griser selon les ressources (même condition qu'au point 1) ; à faire en même temps que le point 1.
3. **Remboursement** : `BPC_GridPlacer.RefundBuilding` doit rendre les ressources (`CostItems` × `CostAmounts`) via `GiveOrDrop` si une ligne existe, et sinon l'objet-bâtiment. À livrer avec le point 1, jamais avant.
4. **Catégories dans le menu** : onglets ou en-têtes à partir de `Category` (tri des entrées par catégorie dans `Event Construct`, ou en-têtes TextBlock). Non fait. Le NamedSlot hérité n'est pas en cause ; créer les widgets à l'exécution.
5. Libellés français et colonne de nom affiché : toujours absents (C++ ou table de textes).
6. Alternative à long terme : ajouter coût et catégorie à `FItemBase` en C++ (par le développeur), puis supprimer `DT_BuildCosts`.
7. À valider en jeu (PIE non lancé) : le timer appelle bien `RefreshCounts` (Object = self par défaut), le compteur « × N » se met à jour pendant que le menu est ouvert (ex. ramasser ou déposer un item), et aucun clic n'est perdu.
