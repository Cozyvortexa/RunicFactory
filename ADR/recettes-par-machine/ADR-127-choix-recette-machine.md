# ADR-127 — Choix de la recette dans l'interface des machines

- **Statut** : implémenté, vérifié en Play sur la fonderie (à confirmer à la souris)
- **Date** : 2026-12-16
- **Fonctionnalité** : recettes par machine (`ADR/recettes-par-machine/`)
- **Tâches roadmap** : M14
- **Complète** : ADR-074, ADR-093, ADR-099, ADR-115, ADR-116, ADR-118

## Contexte

`BP_IO_Factory` déduisait la recette de l'item en entrée (`Set focus recipe`). Le GDD demande une liste de recettes par machine, choisies par le joueur dans un menu. Décision produit : l'entrée continue d'accepter n'importe quel item ; si aucune recette ne correspond, la machine ne fait rien.

## Décision

- Une variable `SelectedRecipe` (nom de ligne de `DT_Basic_Recipe`) par machine. `None` = « Automatique », valeur par défaut.
- Le filtre est posé à deux endroits : dans `Set focus recipe` (seule la ligne choisie peut être retenue) et en tête de `TryStartCraft`, sur les chemins qui démarrent une fabrication (états 0, 2, et 1 sans minuteur actif).
- Changer de recette ne touche ni au minuteur, ni à `FocusRecipe`, ni aux cases : une fabrication en cours se termine avec son ancienne recette, le choix s'applique à la suivante.

## Réalisation

`BP_IO_Factory`
- Variables : `SelectedRecipe`, `SelectedIngredient`, `bNeedRefocus`.
- `IsRecipeAllowed(Index)` (pure), ajoutée en ET à la condition de `Set focus recipe`.
- `SetSelectedRecipe(RowName)` : valide que la ligne existe et figure dans `Recipes`, sinon repasse en Automatique.
- `PrepareRecipe() -> Proceed`, appelée par `TryStartCraft`. En Automatique, elle ne fait rien (sauf une nouvelle déduction, une seule fois après un changement de choix). Avec une recette choisie : si l'entrée est l'ingrédient, `Set focus recipe` ; sinon `ValidRecipe?` = faux, état inactif, pas de fabrication.
- Événement `ChooseRecipe(RowName)` : `SetSelectedRecipe` puis `TryStartCraft`.
- Sauvegarde : clé `Sel` ajoutée à `GetSaveData` ; `ApplySaveData` la relit avant `Set focus recipe`. Clé absente = Automatique.

Interface
- `WBP_BaseFactoryWidget` : `RecipePanel` (masqué par défaut) contenant `RecipeList`.
- `WBP_IO_Factory` : `BuildRecipeList`, appelé après `StartCraftProgress` à chaque ouverture. Une ligne « Automatique » puis une ligne par entrée de `Recipes`. Libellés « Ingrédient → Résultat », noms français dans la map `ItemLabels` (défauts de classe), sinon nom interne de l'item.
- Nouveau `WBP_RecipeRow` : bouton + texte ; le clic appelle `ChooseRecipe` ; la ligne choisie est affichée en orange, les autres en gris.

### Vérifié

En Play, sur une fonderie temporaire créée dans le monde PIE (`bRequiresMana` = faux pour les essais de fabrication), dépôts par `DepositFromInventory`, autosave arrêtée :

| Essai | Résultat |
|---|---|
| Automatique, 2 IronOre | 2 IronIngot |
| Automatique, 2 CopperOre | 2 CopperIngot |
| « Cuivre » choisi, 3 IronOre en entrée | rien fabriqué, les 3 IronOre restent |
| « Cuivre » choisi, 2 CopperOre | 2 CopperIngot |
| Automatique, 3 IronOre, passage à « Cuivre » pendant le 1er craft | le craft en cours donne 1 IronIngot, les 2 IronOre restants sont conservés, rien de plus |
| Retour à Automatique | les 2 restants sont fondus (3 IronIngot au total) |
| `SaveToSlot` (slot temporaire) avec « Cuivre », passage à « Fer », `LoadFromSlot` | « Cuivre » restauré ; du fer déposé ensuite n'est pas fondu |
| `ApplySaveData` avec une map sans clé `Sel` | Automatique |
| Interface ouverte par `DisplayWidget`, `OnClicked` du bouton « cuivre » déclenché | `SelectedRecipe` = `SmeltCopper`, ligne en orange (capture d'écran) |

`Autosave_0.sav` (6086 octets) et `Manuel.sav` (3253 octets) ont la même taille et le même mtime avant et après. Les slots temporaires ont été supprimés. Aucun acteur de test ni changement de niveau sauvegardé.

## Limites

- Pas de clic réel à la souris : le délégué `OnClicked` a été déclenché par script.
- Testé sur la fonderie seulement. Forge et scierie héritent du même code et du même widget, mais n'ont pas été ouvertes.
- Pas d'essai avec livraison par tapis, ni avec mana réelle, ni en build empaqueté.
- Une copie de `Manuel.sav` se charge sans erreur, mais aucune machine IO n'en est ressortie : la compatibilité « ancienne sauvegarde » est prouvée par la map sans clé `Sel`, pas par une vraie fonderie d'une ancienne partie.
- La surbrillance est une teinte de la ligne (texte orange) ; le fond des boutons ne s'affiche pas.
- Panneau en position fixe (1000, 300), vérifié à une seule taille de fenêtre, sans défilement.
- Observé à la lecture du graphe, non testé et non corrigé (préexistant, Automatique devait rester identique) : en Automatique, `TryStartCraft` ne compare pas l'item d'entrée à l'ingrédient de `FocusRecipe`. Un autre minerai arrivé dans l'entrée vide pendant une fabrication (chemin ADR-116) pourrait être transformé avec l'ancienne recette.

## Reste à faire

- Essai à la souris sur les trois machines, et avec des tapis.
- Décider du correctif du point préexistant ci-dessus.
- Nouvelle machine : remplir `Recipes` dans ses défauts de classe ; ajouter les noms français de ses items dans `WBP_IO_Factory.ItemLabels`.
- Copies des trois assets d'avant modification laissées dans `Saved/Temp/ADR127_backup/` (supprimables).
