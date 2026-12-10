# ADR-020 — Les machines déclarent leurs recettes

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : recettes par machine (`ADR/recettes-par-machine/`)
- **Tâches roadmap** : M13, M14
- **Complète** : ADR-016

## Contexte

`DT_Basic_Recipe` décrit les recettes (ingrédient, résultat, durée) sans dire quelle machine les exécute.
L'ADR-016 notait cette limite. Décision du développeur : séparer les recettes de ce qui les exécute, chaque machine indiquant les recettes qu'elle sait faire.

Le mécanisme existe déjà dans le projet : `BP_Manual_Furnace` a une variable `Recipes` (tableau de noms) ; à `BeginPlay`, une boucle lit chaque nom dans `DT_Basic_Recipe` et remplit `Basic_Recipes`. La variable était vide, donc la fonderie ne connaissait aucune recette.

## Décision

- La table de recettes ne change pas : elle ne contient aucune colonne « machine ».
- Chaque machine porte sa liste de noms de recettes (`Recipes`).
- Valeur par défaut de `BP_Manual_Furnace.Recipes` : `Raffinage`, `SmeltIron`, `SmeltCopper`.
- Les recettes `CutStone` et `MakePlank` iront sur la forge et la scierie quand ces machines existeront.

## Conséquences

- Ajouter une recette à une machine revient à ajouter un nom à sa liste.
- Une même recette peut être partagée par plusieurs machines.
- Non testé en jeu : le chargement au `BeginPlay` reste à vérifier.
