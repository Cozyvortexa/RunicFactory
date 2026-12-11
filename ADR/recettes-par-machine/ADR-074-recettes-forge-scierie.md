# ADR-074 — Recettes de la forge et de la scierie, et plan pour les recettes à plusieurs ingrédients

- **Statut** : partiel (recettes simples en place, non testées en jeu ; multi-ingrédients non branchés)
- **Date** : 2026-12-11
- **Fonctionnalité** : recettes (`ADR/recettes-par-machine/`)
- **Tâches roadmap** : M14
- **Complète** : ADR-020, ADR-025, ADR-033

## Contexte

Tâche M14 « Menu de recettes par machine » : chaque machine (enfant de `BP_IO_Factory`) déclare la liste des recettes qu'elle accepte dans sa variable `Recipes` (tableau de noms de lignes de `DT_Basic_Recipe`, ADR-020/033). Deux points restaient ouverts :

1. Doter la forge et la scierie de leurs recettes `CutStone` et `MakePlank`.
2. Brancher les recettes à plusieurs ingrédients (`Struct_Recipe_Multi` / `DT_Recipes_Multi`, ADR-025) sur une machine.

### État des lieux (relevé par Python dans l'éditeur, 2026-12-11)

`DT_Basic_Recipe` (struct `Struct_Basic_Recipe` : IngredientName, ResultName, TimeToMake, InputNeed, OutputProduce) :

| Ligne | Ingrédient | Résultat | Temps | Entrée | Sortie |
|---|---|---|---|---|---|
| Raffinage | IronOre | IronIngot | 0,2 s | 1 | 1 |
| SmeltIron | IronOre | IronIngot | 1,0 s | 1 | 1 |
| SmeltCopper | CopperOre | CopperIngot | 1,0 s | 1 | 1 |
| CutStone | Stone | CutStone | 2,0 s | 1 | 1 |
| MakePlank | Wood | Plank | 2,0 s | 1 | 1 |

`DT_Recipes_Multi` (struct `Struct_Recipe_Multi` : RecipeName, Ingredients[], IngredientAmounts[], ResultName, OutputProduce, TimeToMake, RuneName) :

| Ligne | Ingrédients | Résultat | Temps |
|---|---|---|---|
| IronPlate | 2 × IronIngot | 1 × IronPlate | 2 s |
| CopperCoil | 2 × CopperIngot | 1 × CopperCoil | 2 s |
| Gear | 2 × IronPlate + 1 × CopperIngot | 1 × Gear | 4 s |

`DT_Items` contient déjà tous les items utiles : `Stone`, `CutStone`, `Wood` (pas de `Log`), `Plank`, `IronIngot`, `IronPlate`, `CopperIngot`, `CopperCoil`, `Gear` (icônes et meshes renseignés), ainsi que les bâtiments `ManualFurnace`, `ManualForge`, `ManualSawmill`.

Défauts de classe de `Recipes` :

| Blueprint | Recipes |
|---|---|
| BP_IO_Factory | [Raffinage] |
| BP_Furnace | [Raffinage, SmeltIron, SmeltCopper] |
| BP_Forge | [CutStone] |
| BP_Sawmill | [MakePlank] |

`DT_Recipes_Multi` et `Struct_Recipe_Multi` n'ont aucun référenceur en dehors l'un de l'autre : aucune machine ne les utilise.

### Choix de la recette dans BP_IO_Factory

D'après les fonctions du Blueprint : `TakeInputToSlot` met l'item reçu dans l'unique case `InputStorage` ; `Set focus recipe` (« Set current recipe depending on the item in InputStorage ») parcourt `Recipes`, lit chaque ligne de `DT_Basic_Recipe` et retient la première dont `IngredientName` correspond à l'item de `InputStorage` (sinon log « There is no recipe for this item in this machine ») ; il remplit `FocusRecipe`. `TryStartCraft` (états 0 inactif et 2 bloqué acceptés, ADR-035/068) vérifie `InputNeed` (« Enough Item to start the craft ») puis `StartCraft` consomme l'entrée et produit `OutputProduce × ResultName` dans `OutputStorage` après `TimeToMake`.

Conséquence : la recette est **déduite de l'item entrant** ; une machine n'a qu'une recette active à la fois et un seul type d'ingrédient. À noter : `Raffinage` et `SmeltIron` ont le même ingrédient (IronOre) ; sur le four, `Raffinage` (premier de la liste, 0,2 s) gagne toujours, `SmeltIron` est inatteignable. Ce n'est pas corrigé ici (hors périmètre, à trancher : supprimer `Raffinage` de `BP_Furnace` ou le réserver au debug).

## Décision

1. **Recettes simples** : `CutStone` (Stone → CutStone) reste sur la **forge**, `MakePlank` (Wood → Plank) sur la **scierie**, conformément aux données existantes. Le nom d'item de référence est `Wood` (et non `Log`), identique à celui de `DT_Items` et donc à celui transporté par les belts et l'inventaire. Aucune colonne « machine » n'est ajoutée à `DT_Basic_Recipe` (choix assumé ADR-033 : c'est la machine qui liste ses recettes).
2. **Multi-ingrédients** : on ne les branche **pas** sur `BP_IO_Factory`. Sa logique repose sur une seule case `InputStorage` et sur un `FocusRecipe` de type `Struct_Basic_Recipe` (un ingrédient). Il faudrait changer le type de `FocusRecipe`, ajouter des cases et réécrire `Set focus recipe` / `TryStartCraft` / `StartCraft` en graphe, ce que l'édition de graphe par Python ne permet pas de faire de façon sûre, et ces fonctions sont partagées avec le four, la forge et la scierie. On retient une **machine dédiée « Assembleur »** (proposition ci-dessous), à faire dans une tâche suivante.

### Proposition de conception : BP_Assembler (V03)

- **Classe** : `BP_Assembler`, enfant de `BP_BaseFactory` (pour hériter du mana / de l'énergie et des états `E_Machine_State`), **pas** de `BP_IO_Factory`, afin de ne pas toucher le comportement des machines à une entrée.
- **Variables** :
  - `Recipes` : tableau de `Name` (lignes de `DT_Recipes_Multi`), ex. `[IronPlate, CopperCoil, Gear]`.
  - `FocusRecipe` : `Struct_Recipe_Multi` + `FocusRecipeName` : `Name`.
  - `InputSlots` : tableau de `InventorySlot`, taille = `Ingredients.Num()` de la recette focus (max 3 au départ).
  - `OutputStorage` : `InventorySlot` (identique à `BP_IO_Factory`).
- **Choix de la recette** : explicite (le joueur la choisit dans un widget `WBP_Assembler`, liste construite à partir de `Recipes`) plutôt que déduite de l'item entrant, car un même item (IronPlate, CopperIngot) peut servir plusieurs recettes. `SetFocusRecipe(Name)` vide/rend les entrées non compatibles et redimensionne `InputSlots` en assignant à chaque case l'item `Ingredients[i]`.
- **Entrée** : `TakeInputToSlot(Item)` cherche l'index `i` tel que `Ingredients[i] == Item.ItemName` et empile dans `InputSlots[i]` (refus sinon : l'item reste sur le belt). Un seul `BP_InputPort` suffit (les belts peuvent apporter des items mélangés) ; plusieurs ports possibles plus tard.
- **Craft** : `TryStartCraft` (états 0 et 2, comme ADR-035/068) vérifie pour tout `i` que `InputSlots[i].Number >= IngredientAmounts[i]` et que `OutputStorage` peut recevoir `OutputProduce × ResultName` ; `StartCraft` consomme toutes les quantités, attend `TimeToMake`, produit la sortie. `RuneName` (actuellement `None`) est ignoré tant qu'il n'est pas défini.
- **Données** : rien à ajouter ; `DT_Recipes_Multi` est déjà conforme. Ajouter une ligne `Assembler` (ItemType Building, `BuildingActorClass = BP_Assembler`) dans `DT_Items` au moment de la création de la classe.
- **Alternative** : déplacer la logique de stockage/craft multi-entrées dans un composant C++ (`URecipeCrafterComponent`, module `RunicFactory`) réutilisable par toutes les machines, puis faire de la recette simple un cas particulier (1 ingrédient). Plus propre à terme, mais plus coûteux ; à envisager si d'autres machines multi-entrées arrivent.

## Réalisation

- État des lieux complet fait par `ue_python` (tables, items, défauts `Recipes`, lecture des noms de fonctions de `BP_IO_Factory`).
- **Aucun asset modifié** : les lignes `CutStone` et `MakePlank` existaient déjà dans `DT_Basic_Recipe`, les items `Stone`, `CutStone`, `Wood`, `Plank` dans `DT_Items`, et `BP_Forge.Recipes = [CutStone]`, `BP_Sawmill.Recipes = [MakePlank]` étaient déjà renseignés. Rien n'a donc été compilé ni sauvegardé (pas de « Save All » ; `BP_FirstPersonCharacter` non touché).
- Recettes effectives par machine :
  - Four (`BP_Furnace`) : IronOre → IronIngot (Raffinage, 0,2 s), CopperOre → CopperIngot (1 s).
  - Forge (`BP_Forge`) : Stone → CutStone (2 s).
  - Scierie (`BP_Sawmill`) : Wood → Plank (2 s).

## Reste à faire

- **Tester en jeu** (non fait) : placer une forge et une scierie, y déposer (inventaire ou belt) du `Stone` et du `Wood` ; vérifier `CutStone` / `Plank` en sortie après 2 s, et qu'un item non prévu (ex. Wood dans la forge) est refusé avec le log « There is no recipe for this item in this machine ».
- **Source de Stone et Wood** : aucun gisement ni arbre récoltable n'a été trouvé dans le projet ; en test, il faut les donner au joueur (inventaire de départ / commande de debug) tant qu'un extracteur ou une récolte ne les produit pas.
- **Doublon IronOre sur le four** : choisir entre `Raffinage` et `SmeltIron`.
- **Multi-ingrédients** : créer `BP_Assembler` selon la proposition ci-dessus (ou le composant C++), son widget de sélection de recette et sa ligne `DT_Items`. La partie (2) de M14 reste **en cours**.
