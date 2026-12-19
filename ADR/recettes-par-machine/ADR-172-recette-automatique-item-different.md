# ADR-172 — Recette Automatique : un minerai différent n'est plus fondu avec l'ancienne recette

- **Statut** : PARTIEL. Implémenté, compilé et sauvegardé ; NON rejoué en jeu (voir Limites).
- **Date** : 2026-12-18
- **Fonctionnalité** : recettes par machine (`ADR/recettes-par-machine/`)
- **Tâches roadmap** : M14
- **Complète** : ADR-127 (point « observé, non corrigé »), ADR-115, ADR-116, ADR-128

## Contexte
Défaut relevé à la lecture de graphe : en mode « Automatique » (`SelectedRecipe` = None), un minerai différent arrivé dans l'entrée pendant une fabrication était consommé avec l'ancienne recette (ex. cuivre transformé en lingot de fer). Causes lues dans `BP_IO_Factory` :
- `Get item` ne recalcule pas la recette en état 1 ;
- en fin de craft, `PrepareRecipe` en Automatique ne refaisait la déduction (`Set focus recipe`) que si `bNeedRefocus` était vrai (seul `SetSelectedRecipe` le met à vrai) ;
- dans `TryStartCraft`, `IngredientName` n'est relié à rien : la condition teste `ValidRecipe?` et le nombre en entrée, pas l'item.

## Décision
Plus petite modification : dans `PrepareRecipe`, branche Automatique uniquement, la condition « refaire la déduction » devient `bNeedRefocus OU (nom de l'item en entrée != IngredientName de FocusRecipe)`. Si les deux diffèrent, le chemin existant s'exécute : `bNeedRefocus` remis à faux, `Set focus recipe`, `ValidRecipe?` = succès, retour `Proceed`. Aucune recette ne correspond : `ValidRecipe?` = faux, la condition de `TryStartCraft` échoue, rien n'est consommé, pas de mana.
Inchangé : recette choisie manuellement (branche `SelectedRecipe` != None, intacte), machines à recette unique (entrée acceptée telle quelle, aucune fabrication sans recette correspondante : choix du développeur, ADR-128), `TryStartCraft` lui-même.

## Réalisation
`BP_IO_Factory`, graphe `PrepareRecipe` seulement : 4 nœuds ajoutés (Get FocusRecipe, Break Struct Basic Recipe, `NotEqual (Name)`, `OR Boolean`) ; le nom d'item vient du `Break Item Base` déjà présent ; sortie du OR reliée à la condition du Branch qui testait `bNeedRefocus`. Compilé : 0 erreur, 0 avertissement ; sauvegardé par l'outil d'édition (pas de save-all).

| Point | Statut |
|---|---|
| `BP_IO_Factory` compile, 0 erreur / 0 avertissement | Vérifié (retour de compilation) |
| BP_Furnace, BP_Forge, BP_Sawmill, BP_Washer : `BS_UpToDate`, `hasCompileErrors` = faux | Vérifié (lecture, après modification) |
| Pas de relance infinie : `PrepareRecipe` n'est appelé que depuis `TryStartCraft` (états 0, 2, 1 sans minuteur) ; sur échec, le `else` du Branch `ValidRecipe?` ET nombre n'a aucune sortie : fin sans boucle | Vérifié à la lecture du graphe |
| Pas de mana sans craft : `ConsumeMana` est après ce Branch et avant la consommation de l'entrée ; un refocus raté n'y arrive pas | Vérifié à la lecture du graphe |
| Entrée vide : sortie anticipée de `TryStartCraft` avant `PrepareRecipe` | Vérifié à la lecture du graphe |
| Cuivre après fer en Automatique : lingot de cuivre, pas de fer | NON vérifié en jeu |
| Item sans recette en Automatique : rien consommé, mana intacte | NON vérifié en jeu |
| Recette choisie, machines à recette unique, tapis, sauvegarde/chargement : inchangés | NON vérifié en jeu (non modifiés par construction) |

## Limites honnêtes
- Aucun essai en jeu (pas de PIE : éditeur partagé). Conclusions tirées de la lecture de graphe et de la compilation.
- Le craft en cours n'est pas interrompu : un item différent arrivé pendant le minuteur attend la fin (état 1 avec minuteur actif ne passe pas par `PrepareRecipe`). Comportement voulu (ADR-127).
- Si l'item en entrée ne correspond à aucune recette, il reste bloqué dans l'entrée (comme en recette choisie, ADR-127) ; il bloque aussi les suivants.
- Un lot différent mélangé à l'entrée n'est pas traité : l'entrée est un seul emplacement (ADR-116).
- Non lus faute de temps : ADR-129, ADR-131, ADR-115, ADR-116, ADR-068 (ADR-127, ADR-154 lus). Les enfants n'ont été relus que par leur état de compilation.
- Point à trancher, NON modifié : `ManaDemandPerSecond` hérité = 20 (BP_Furnace, BP_Sawmill, BP_Washer, base IO) contre 10 dans le GDD ; BP_Forge est à 40. Valeur à décider par le développeur.

## Reste à faire
1. Rejouer en jeu : fonderie en Automatique, 2 minerais différents (fer puis cuivre) sur un tapis ; attendre la fin du 1er craft : le 2e doit donner un lingot de cuivre, pas de fer.
2. Rejouer : item sans recette en entrée, vérifier absence de consommation d'entrée et de mana.
3. Rejouer : recette choisie manuellement, forge/scierie/laveuse, sauvegarde/chargement.
4. Trancher `ManaDemandPerSecond` (20 vs GDD 10).
