# ADR-131 — Menu des recettes en tableau, à largeur fixe et défilant

- **Statut** : implémenté, vérifié en Play (clics déclenchés par script, captures regardées ; molette et souris réelle non testées)
- **Date** : 2026-12-17
- **Fonctionnalité** : recettes par machine (`ADR/recettes-par-machine/`)
- **Tâches roadmap** : M14
- **Complète** : ADR-127, ADR-129

## Contexte

Le menu d'ADR-129 s'ouvrait dans un panneau sombre plus large que l'en-tête, la deuxième ligne dépassait du fond et les temps touchaient la flèche suivante. Demandes : même largeur replié et déplié, chevron à la place de « + / - », séparateurs entre les lignes, fond ajusté au nombre de recettes, défilement quand la liste est longue.

## Décision

- Largeur unique de 230 unités, imposée par un `Spacer` dans `RecipeBox` : l'en-tête et la liste la partagent.
- Le fond sombre ne porte plus que la liste : `RecipeListBg` > `RecipeListSize` (hauteur max 520) > `RecipeScroll` > `RecipeList`. Liste repliée = hauteur nulle.
- Le chevron est un « < » tourné : -90° (bas) replié, +90° (haut) déplié.
- Le séparateur fait partie de la ligne (`RowSep`, en haut de chaque ligne).
- Aucun changement de `BP_IO_Factory`, de la sélection ni de la sauvegarde.

## Réalisation

- `WBP_BaseFactoryWidget` : `RecipePanel` transparent et sans marge ; `RecipeHeaderRow` (texte « Recette » + `RecipeChevron`) ; `RecipeListBg`, `RecipeListSize`, `RecipeScroll`, `RecipeWidth` ; le clic sur l'en-tête règle l'angle du chevron.
- `WBP_IO_Factory` : `BuildRecipeList` remet « Recette » et le chevron vers le bas.
- `WBP_RecipeRow` : `RowSep` ajouté ; emplacement de `RowRoot` dans le canvas en hauteur automatique (il réservait 340 × 38 fixes, cause du dépassement) ; bouton des lignes à icônes sans cadre gris (fond léger au survol et à l'appui).
- Copies d'avant modification : `Saved/Temp/ADR131_backup/` (supprimables).

### Vérifié

En Play, machines temporaires, autosave arrêtée. Recettes changées uniquement sur l'acteur temporaire. Captures dans `Saved/Screenshots/`.

| Essai | Résultat |
|---|---|
| Ouverture | liste repliée, chevron vers le bas (`ADR131_01_replie.png`, prise avant les derniers réglages des lignes, en-tête inchangé depuis) |
| Fonderie, 2 recettes, dépliée | même largeur que l'en-tête, chevron vers le haut, fond arrêté sous la dernière ligne, séparateurs, ligne cuivre choisie en orange (`ADR131_02_deplie_fonderie.png`) |
| Scierie, 1 recette | fond arrêté sous la ligne unique, « 2 s » sous la flèche (`ADR131_03_deplie_1_recette.png`) |
| Fonderie, 15 recettes (doublons) | liste coupée avant le bas de la fenêtre machine, barre de défilement (`ADR131_04_15_recettes_haut.png`) |
| Même liste, `ScrollToEnd` par script | dernières lignes visibles, barre en bas (`ADR131_05_15_recettes_bas.png`) |
| Clic sur une ligne à icônes (délégué déclenché) | `SelectedRecipe` = `SmeltCopper` |
| Clic sur « Automatique » (délégué déclenché) | `SelectedRecipe` = `None` |
| Second clic sur l'en-tête (délégué déclenché) | liste masquée, angle du chevron revenu à -90 |

Après les essais : Play arrêté, aucun paquet non sauvegardé, aucun acteur de test dans le niveau. `Autosave_0.sav` (6086 octets) et `Manuel.sav` (3253 octets) : même taille et même mtime qu'au début.

## Limites

- **Molette non testée** : le défilement a été fait par script. Le `ScrollBox` est réglé pour consommer la molette, sans essai réel.
- Aucun clic réel à la souris ; survol des lignes non regardé.
- Glisser-déposer et cases entrée/sortie non rejoués. Aucun de leurs widgets ni graphes n'a été modifié.
- Forge et laveuse non ouvertes (même widget). La fonderie à 2 recettes a été obtenue en posant `SmeltIron` + `SmeltCopper` sur l'acteur de test (les défauts de `BP_IO_Factory` ne contiennent que `SmeltIron`).
- « ×N » et nom de repli sans icône : code non modifié, non revus en capture.
- La hauteur max est une constante (520 unités, `RecipeListSize`), pas un calcul sur le bas de la fenêtre. Vérifiée à une seule taille de fenêtre. À revoir si le panneau est déplacé.
- La ligne choisie s'affiche maintenant avec un fond orange ; l'ancien « < » orange s'y confond.

## Reste à faire

- Essai à la souris : molette, survol, glisser-déposer, les quatre machines.
- Ajuster au goût : largeur (230), hauteur max (520), opacité des séparateurs (0,35).
