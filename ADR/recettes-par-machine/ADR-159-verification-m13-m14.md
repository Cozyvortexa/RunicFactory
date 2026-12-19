# ADR-159 — Vérification statique de M13 (fonderie, forge, laveuse) et M14 (menu de recettes)

- **Statut** : PARTIEL. Vérification en lecture seule de l'éditeur (assets, tables, graphes). Aucun test en jeu. M13 et M14 ne sont pas à passer en Terminé.
- **Date** : 2026-12-18
- **Fonctionnalité** : machines de tier 1 (`ADR/machines/`) et recettes par machine (`ADR/recettes-par-machine/`)
- **Tâches roadmap** : M13, M14
- **Complète** : ADR-128, ADR-127, ADR-129, ADR-131 (et lit ADR-021, 033, 074, 099, 115, 116, 118)

## Contexte

M13 et M14 sont « En cours ». Leurs ADR (128, 127, 129, 131) décrivent des essais par script en Play, jamais à la souris. Question : peut-on les clore sans test à la main ? Cet ADR contrôle ce qui se contrôle sans jouer, et tranche le risque noté dans ADR-127 (mode Automatique, minerai différent arrivé pendant une fabrication).

Contrainte : éditeur ouvert sur le menu principal (`/Game/MainMenu/MainMenu`). Opérations de lecture seulement (`inspect_data_table`, `get_blueprint_details`, `inspect_graph`, `inspect_class` cdo, `validate_assets`, `query_asset`). Aucun asset modifié ou sauvegardé, pas de Play. Sources C++ lues pour la sauvegarde et le réseau de mana.

## Décision

- M13 et M14 restent « En cours ». Chacune a au moins un essai à la main qui ne peut pas être remplacé par une lecture statique.
- Le risque d'ADR-127 est **confirmé par lecture du graphe** (pas reproduit en jeu). Il devient un défaut à corriger, à traiter avant de clore M14, car il touche aussi la laveuse (voir plus bas).

## Réalisation

### Constaté (lecture seule, 2026-12-18)

| Contrôle | Résultat |
|---|---|
| `validate_assets` + Data Validation sur `BP_Washer`, `BP_IO_Factory`, `BP_Furnace`, `BP_Forge`, `BP_Sawmill`, `BP_FortuneGenerator`, `WBP_RecipeRow`, `WBP_IO_Factory`, `WBP_BaseFactoryWidget`, `DT_Basic_Recipe`, `DT_Items`, `DT_BuildCosts` | 12 assets chargés, 0 invalide |
| `BP_Washer` | parent `BP_IO_Factory_C`, `BS_UpToDate`, sans erreur de compilation ; `Recipes` = `WashStone` ; ports (0, 70, 35) et (0, -70, 35) comme la fonderie ; `Speed` 1, `bRequiresMana` vrai, mana max 100, `EnergyCostPerCraft` 10 |
| `BP_Furnace`, `BP_Forge`, `BP_Sawmill` | enfants de `BP_IO_Factory_C` ; `Recipes` : fonderie `SmeltIron` + `SmeltCopper`, forge `CutStone`, scierie `MakePlank` |
| `DT_Basic_Recipe` | 5 lignes, toutes avec `OutputProduce` = 1 : `SmeltIron`, `SmeltCopper`, `CutStone` (2 s), `MakePlank` (2 s), `WashStone` (Stone -> Gravel, 1 s, `InputNeed` 1) |
| `DT_Items` | `Washer` (Building, `BuildingActorClass` = `BP_Washer_C`, pile 1) et `Gravel` (Resource, pile 100, icône et mesh de `Stone`) présents |
| `DT_BuildCosts` | `Washer` : Production, Stone x10 (identique à `ManualFurnace`) |
| `WBP_IO_Factory.ItemLabels` | `Gravel` -> « Gravier », `Washer` -> « Laveuse » |
| `BP_FortuneGenerator.MachineNames` | `BP_Washer_C` -> « Laveuse » |
| `BP_IO_Factory` | compilé ; fonctions `IsRecipeAllowed`, `PrepareRecipe`, `SetSelectedRecipe`, événement `ChooseRecipe` ; variables `SelectedRecipe`, `SelectedIngredient`, `bNeedRefocus` présentes (conforme à ADR-127) |
| `WBP_RecipeRow` | existe et charge |
| `Source/RunicFactory` (`SaveSystem.cpp`, `ManaNetwork.cpp`) | aucune référence aux classes des machines : pas de liste blanche à compléter pour la laveuse (conforme à ADR-128) |

Le nombre de lignes de `DT_Items` (27) et de `DT_BuildCosts` (12) est cohérent avec les ADR. Pas de comparaison ligne à ligne avec l'état d'avant ADR-128 : seul l'état actuel est lu.

### Risque « Automatique » : confirmé dans le graphe

Chemin lu dans `BP_IO_Factory` (graphes `TryStartCraft`, `PrepareRecipe`, `EventGraph`) :

1. Fabrication en cours (état 1, minuteur actif). L'entrée a été vidée au démarrage si elle ne contenait que `InputNeed` items. Un autre item (ex. `CopperOre` pendant une fonte de fer) peut y entrer par tapis. L'événement « Get item » ne recalcule pas la recette tant que `MachineState` = 1 (ADR-116) et appelle seulement `TryStartCraft`, qui ne fait rien tant que le minuteur est actif.
2. Fin de fabrication : `StartCraft` crée la sortie, met l'état à 0 et appelle `TryStartCraft`. En état 0, `PrepareRecipe` avec `SelectedRecipe` = `None` ne rappelle `Set focus recipe` que si `bNeedRefocus` est vrai ; ce booléen n'est mis à vrai que par `SetSelectedRecipe`. Donc ici : pas de nouvelle déduction, `Proceed` = vrai.
3. La condition de démarrage de `TryStartCraft` est `ValidRecipe?` ET `nombre en entrée >= FocusRecipe.InputNeed`, puis le test de place en sortie (nom de l'item en sortie = `ResultName` de `FocusRecipe`, ou sortie vide). Dans ce graphe, la sortie `IngredientName` de `FocusRecipe` n'est reliée à rien : **le nom de l'item en entrée n'est jamais comparé à l'ingrédient**.
4. Résultat prévu : le minerai arrivé est consommé avec l'ancienne recette (cuivre transformé en lingot de fer, si la sortie est vide ou contient du fer). Même chose avec l'état 1 sans minuteur actif (chemin d'ADR-115/116).

Portée : fonderie à 2 recettes (fer/cuivre). Sur les machines à recette unique (forge, scierie, laveuse), l'entrée accepte n'importe quel item (décision d'ADR-127) : un item quelconque arrivé pendant une fabrication serait transformé par la recette unique (ex. du bois lavé en gravier). Le sens exact dépend de l'ordre d'arrivée ; la lecture du graphe ne montre aucun garde-fou.

Ce n'est pas reproduit en jeu : c'est une lecture de graphe. Le défaut est préexistant à ADR-127 (le filtre de recette choisie, lui, bloque ce cas car `PrepareRecipe` vérifie l'ingrédient).

Correctif pressenti, non appliqué : dans `PrepareRecipe`, en Automatique, comparer le nom de l'item en entrée à `FocusRecipe.IngredientName` et appeler `Set focus recipe` si différent (ou ajouter ce test en ET dans la condition de `TryStartCraft`). À jouer ensuite avec 2 minerais sur tapis.

## Limites honnêtes

- **Rien n'a été joué.** Aucun Play, aucune pose à la souris, aucune ouverture de l'interface, aucune capture. Toutes les constatations viennent des assets sur disque ou ouverts dans l'éditeur.
- `validate_assets` prouve que les assets chargent et passent la Data Validation ; il ne prouve pas que la logique ou l'affichage sont corrects.
- Disposition des widgets (`RecipeScroll`, `RecipeChevron`, largeur 230, hauteur max 520) : non relue. La recherche de texte n'indexe pas les noms de widgets, donc l'existence de `RecipeScroll` n'est ni confirmée ni infirmée ici ; seul le chargement sans erreur de `WBP_BaseFactoryWidget` est établi.
- Les essais par script des ADR 127, 128, 129, 131 (fabrications, sauvegarde, remboursement, captures) n'ont pas été rejoués ; ils sont repris tels quels.
- Débit réel (1 item/s) et mana : non mesurés. `ManaDemandPerSecond` de la laveuse vaut 20 (hérité), alors que le GDD annonce 10 mana/s ; écart non tranché (déjà noté dans ADR-128).
- `Gravel` garde l'icône et le mesh de `Stone`. Le menu B affichera « Washer » (pas de nom français côté `ItemBase`, ADR-128).
- Le raisonnement sur le défaut « Automatique » vient d'un graphe de 61 nœuds (`TryStartCraft`) et de 102 nœuds (`EventGraph`) lus par programme ; une branche mal interprétée est possible tant que le cas n'est pas rejoué.

## Reste à faire

### M13 (non terminée)
- Test en jeu de la laveuse : poser avec B (aperçu, grille, coût Stone x10), brancher le mana, ouvrir avec E, déposer de la pierre, relier par tapis (entrée et sortie), récupérer le gravier, démolir avec X.
- Test à la main de la fonderie et de la forge de la même façon (pose, E, tapis).
- Décider de la recette provisoire `WashStone` (1 Stone -> 1 Gravel) quand les « débris » du GDD seront définis ; décider si les 20 mana/s hérités doivent passer à 10.
- Mesh de la laveuse, mesh et icône du gravier, nom français dans le menu B.

### M14 (non terminée)
- Corriger puis rejouer le défaut du mode Automatique (voir ci-dessus), idéalement avec deux minerais sur tapis dans l'ordre fer, cuivre.
- Essai à la souris : molette dans la liste, survol, clic sur les lignes, sur les quatre machines (fonderie, forge, scierie, laveuse), avec tapis.
- Vérifier la forge, la scierie et la laveuse ouvertes (ADR-127, 129, 131 ne les ont pas toutes ouvertes).
- Copies d'avant modification dans `Saved/Temp/ADR127_backup/`, `ADR128_backup/`, `ADR129_backup/`, `ADR131_backup/` (supprimables une fois les deux tâches closes).
