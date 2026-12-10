# ADR-027 — Machines posables : lignes Building dans DT_Items

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : machines posables (`ADR/machines-posables/`)
- **Tâches roadmap** : M07, M13

## Contexte

Le GridPlacer pose les bâtiments à partir de la hotbar : il lit dans `DT_Items` les lignes `ItemType = Building` et leur `BuildingActorClass` (ADR-009).
Seules `Storage` et `Belt` existaient. Les machines (extracteur, fonderie, forge, scierie, générateur de fortune) ne pouvaient donc pas être posées par le joueur.

## Décision

Ajouter dans `/Game/Structure/Storage/DT_Items` une ligne `Building` par machine, calquée sur `Storage` (pile de 1, mesh `None`, hologramme `None`) :
- `Extractor` : `BP_Extractor`
- `ManualFurnace` : `BP_Manual_Furnace`
- `ManualForge` : `BP_Manual_Forge`
- `ManualSawmill` : `BP_Manual_Sawmill`
- `FortuneGenerator` : `BP_FortuneGenerator`

On vérifie d'abord que chaque classe existe ; une classe absente n'est pas ajoutée et est notée ici.

Le joueur obtient ces items par la hotbar, comme `Storage` et `Belt` aujourd'hui.

## Conséquences

- Les machines deviennent posables via le placeur existant.
- Dette : le coût de construction en ressources prévu par le GDD n'existe pas encore ; le mesh d'aperçu (hologramme) reste vide.

## Réalisation

- Les cinq classes existent (vérifié avec `exists`) et les cinq lignes ont été ajoutées : `DT_Items` passe de 16 à 21 lignes, les lignes existantes sont inchangées.
- Non testé en jeu : la pose de chaque machine par le placeur, en particulier `BP_FortuneGenerator` (acteur sans ports, ADR-026) et les machines manuelles (ports et câbles).
