# ADR-021 — Forge et scierie

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : machines forge et scierie (`ADR/machines-forge-scierie/`)
- **Tâche roadmap** : M13
- **S'appuie sur** : ADR-020 (chaque machine déclare ses recettes)

## Contexte

Les recettes `CutStone` (pierre vers pierre taillée, 2 s) et `MakePlank` (bois vers planche, 2 s) existent dans `DT_Basic_Recipe` mais aucune machine ne les exécute.
Seule `BP_Manual_Furnace` existe, avec la liste `Recipes` : `Raffinage`, `SmeltIron`, `SmeltCopper`.

## Décision

- Dupliquer `BP_Manual_Furnace` en `BP_Manual_Forge` (`Recipes` = `CutStone`) et `BP_Manual_Sawmill` (`Recipes` = `MakePlank`), dans `/Game/Blueprint/ManualFactory/`.
- Les copies héritent de `BP_BaseFactory` comme la fonderie. Seule la liste `Recipes` change.
- La fonderie et `BP_BaseFactory` ne sont pas modifiées.

## Conséquences

- Aucune des deux machines n'est placée dans le niveau.
- Dette : ajouter les deux machines à `DT_Items` (type Building) pour pouvoir les poser par la hotbar, et leur donner leurs propres meshes (elles gardent ceux de la fonderie).
