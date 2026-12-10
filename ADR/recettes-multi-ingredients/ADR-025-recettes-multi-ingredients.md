# ADR-025 — Recettes à plusieurs ingrédients (tier 2)

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : recettes à plusieurs ingrédients (`ADR/recettes-multi-ingredients/`)
- **Tâche roadmap** : M14
- **Complète** : ADR-016, ADR-020

## Contexte

`Struct_Basic_Recipe` ne porte qu'un ingrédient (`IngredientName`, `InputNeed`) et un résultat. Les recettes du tier 2 du GDD en demandent plusieurs : plaques de fer, bobines de cuivre, engrenages (plaques de fer + cuivre).
`BP_Manual_Furnace` lit `DT_Basic_Recipe` par `GetDataTableRow` avec cette structure : la modifier casserait la fonderie.

## Décision

Créer à côté, sans toucher à l'existant :
- `/Game/Structure/Struct_Recipe_Multi` : `RecipeName` (Name), `Ingredients` (Array<Name>), `IngredientAmounts` (Array<int>), `ResultName` (Name), `OutputProduce` (int), `TimeToMake` (float), `RuneName` (Name, vide si aucune rune n'est consommée).
- `/Game/Structure/DT_Recipes_Multi`, liée à cette structure, avec les recettes du tier 2 :
  - `IronPlate` : 2 `IronIngot` donnent 1 `IronPlate`, 2 s.
  - `CopperCoil` : 2 `CopperIngot` donnent 1 `CopperCoil`, 2 s.
  - `Gear` : 2 `IronPlate` + 1 `CopperIngot` donnent 1 `Gear`, 4 s.
- Ajout des items `IronPlate`, `CopperCoil`, `Gear` dans `DT_Items` (ressources, pile de 100, mesh provisoire `Minecraft`).

## Conséquences

- `Struct_Basic_Recipe`, `DT_Basic_Recipe` et la fonderie ne changent pas.
- Tâche suivante : brancher une machine sur `DT_Recipes_Multi` (liste de `RecipeName` par machine, comme l'ADR-020) et gérer la consommation de plusieurs ingrédients.
- Les durées et quantités sont provisoires (équilibrage à faire). `RuneName` est prévu mais non utilisé par ces trois recettes.

## Réalisation

- `Struct_Recipe_Multi` et `DT_Recipes_Multi` créées, trois recettes importées et relues avec `inspect_data_table`.
- `IronPlate`, `CopperCoil`, `Gear` ajoutés à `DT_Items` (16 lignes au total) ; les 13 lignes existantes sont inchangées. L'ordre des lignes affiché par l'éditeur diffère, sans effet.
