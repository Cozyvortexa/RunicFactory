# ADR-175 — Machines multi-ingrédients : socle BP_MultiIO_Factory (début)

- **Statut** : PARTIEL. Boucle de craft multi-ingrédients compilée ; assembleur branché via de nouvelles classes BP_MultiAssembler / BP_MultiEngraver (lignes DT_Items repointées) ; rien testé en jeu.
- **Date** : 2026-12-19
- **Fonctionnalité** : machines multi-ingrédients (`ADR/machines/`)
- **Tâches roadmap** : V03
- **Complète** : ADR-025, ADR-127, ADR-129, ADR-131, ADR-172, ADR-174

## Contexte
`BP_IO_Factory` ne gère qu'un ingrédient (`InputStorage`, `FocusRecipe` de type `Struct_Basic_Recipe`). `DT_Recipes_Multi` (IronPlate, CopperCoil, Gear) n'a aucun consommateur. Budget de la session : 10 minutes, largement consommé par la lecture du contexte et de l'outil d'édition de graphes.

## Décision
`BP_MultiIO_Factory` (`/Game/Blueprint/Factory/`, enfant de `BP_IO_Factory`) porte sa propre boucle, sans toucher à celle du parent :
- `MultiStock` (Map nom -> int) : stockage interne multi-ingrédients ; `MultiRecipes` (Array<name>, publique) : recettes de `DT_Recipes_Multi`, distincte de `Recipes` (lue par `WBP_IO_Factory`).
- `MultiDrain` : vide la case d'entrée unique `InputStorage` (alimentée par le « Get item » du parent) dans `MultiStock`. Le tapis alimente donc le stock sans surcharge du parent.
- `MultiRecipeSatisfied(RecipeName)` : tous les ingrédients présents en quantité suffisante. `MultiConsume` : les retire.
- `MultiPickRecipe` : première recette satisfaite de `MultiRecipes` ayant de la place en sortie (`HasRoomFor`), `ConsumeMana(EnergyCostPerCraft)` (ou `bRequiresMana` faux), consomme, mémorise `MultiCurrent` / `MultiTime`.
- `MultiProduce` : `CreateItem(OutputStorage, ligne DT_Items de ResultName, OutputProduce)`.
- Événements `MultiTick` (minuteur 0,25 s lancé après le BeginPlay parent : drain, choix, minuteur de fin `TimeToMake`) et `MultiFinish` (produit, relance au tick suivant).

## Réalisation
| Élément | Résultat | Vérifié |
|---|---|---|
| `BP_MultiIO_Factory` | classe + 7 fonctions + 2 événements | compilé 0 erreur / 0 avertissement, sauvegardé (relu : hasCompileErrors faux) |
| Stock, satisfaction, consommation, choix, production | nœuds câblés | compilation seulement ; jamais exécutés |
| Parent `BP_IO_Factory`, `BP_BaseFactory` | NON modifiés | oui |
| `BP_MultiAssembler` (enfant de `BP_MultiIO_Factory`) | créé ; `Recipes` vide, `MultiRecipes` = IronPlate, CopperCoil, Gear (relus) | compilé, `hasCompileErrors` faux |
| `BP_MultiEngraver` | créé ; `Recipes` vide, `MultiRecipes` vide (runes : décision en attente) | compilé, 0 erreur ; cube, ports d'entrée/sortie hérités relus |
| `BP_Assembler` / `BP_Engraver` | NON modifiés, NON supprimés (à supprimer par l'utilisateur) ; ils n'avaient aucun composant propre, les nouveaux enfants sont équivalents | oui |
| `DT_Items` lignes `Assembler`, `Engraver` | seul le champ `BuildingActorClass` modifié (update_row, 7 autres champs conservés) -> `BP_MultiAssembler_C` / `BP_MultiEngraver_C` | ligne `Assembler` relue ; `Engraver` : retour de l'outil « fieldsWritten 1, fieldsPreserved 7 », non relue |
| `DT_BuildCosts` | comparé aux 13 bâtiments de `DT_Items` : tous ont déjà une ligne (14 lignes dont Belt, Assembler, Engraver) ; aucune ligne ajoutée, rien à ajouter | oui |
| Sauvegarde ADR-091/093 de `MultiStock` | NON | |
| Relecture du graphe : pas de boucle sans consommation | `MultiTick` : drain, puis `MultiPickRecipe` seulement si `bMultiCrafting` faux ; la mana n'est dépensée qu'après `MultiRecipeSatisfied` ET place en sortie ; si la mana échoue rien n'est consommé ; `MultiFinish` remet `bMultiCrafting` à faux, y compris ligne introuvable | lecture de ma construction, pas d'exécution |
| Jeu | NON | aucun test en jeu |

## Limites honnêtes
- Cas limites : une recette sans ingrédient serait satisfaite sans rien consommer (aucune des 3 recettes) ; `TimeToMake` = 0 laisserait `bMultiCrafting` vrai (minuteur 0 = effacé). Avec `bRequiresMana` faux, `ConsumeMana` est quand même appelé et peut débiter de la mana disponible.
- `BP_Assembler`/`BP_Engraver` restent dans le projet (inertes) tant que l'utilisateur ne les supprime pas ; les parties déjà posées avec l'ancienne classe ne changent pas.
- `Recipes` hérité vaut `("SmeltIron")` sur `BP_MultiIO_Factory` (non vidé) ; les deux classes enfants l'ont vidé.
- Le « Get item » du parent appelle encore `TryStartCraft` avec la case d'entrée avant le drain : avec `Recipes` vide `ValidRecipe?` reste faux, mais le comportement n'est pas testé.
- `CreateItem` reçoit `OutputStorage` ; non vérifié qu'il écrit bien dans la variable (passage par référence supposé). `EnergyCostPerCraft` est utilisé comme coût de mana (hypothèse, le parent peut en utiliser un autre).
- Fin de craft : le minuteur n'est pas sauvegardé, un craft en cours est perdu au chargement (ingrédients déjà consommés). Barre de progression et widget E : inchangés, une seule entrée affichée, menu de recettes multi absent.
- Aucun C++ écrit.

## Reste à faire
1. Supprimer `BP_Assembler` et `BP_Engraver` (utilisateur) ; relire la ligne `Engraver` de `DT_Items` ; recettes de graveuse après décision sur les runes.
2. Tests en jeu (dépôt de plusieurs items, Gear = 2 IronPlate + 1 CopperIngot, sortie pleine, mana).
3. Sauvegarde de `MultiStock`, de `MultiCurrent` et du minuteur (ADR-091/093).
4. Widget : afficher plusieurs entrées et recettes multi.
5. Sauvegarde de `MultiStock` non faite (ADR-093) : un chargement perd le stock multi.
