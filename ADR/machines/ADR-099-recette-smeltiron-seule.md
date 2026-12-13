# ADR-099 — Recette de fonte du minerai de fer : SmeltIron

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-13
- **Fonctionnalité** : machines (`ADR/machines/`)
- **Tâches roadmap** : M13, M14
- **Corrige** : ADR-074, ADR-085

## Contexte
`DT_Basic_Recipe` contenait deux recettes pour le minerai de fer (`IronOre` → `IronIngot`) : `Raffinage` (0,2 s par craft, soit 50 mana/s) et `SmeltIron` (1 s, 10 mana/s). `Set focus recipe` retient la première recette de `Recipes` dont `IngredientName` correspond à l'item d'entrée ; `Raffinage` étant en tête de `BP_Furnace.Recipes`, elle masquait toujours `SmeltIron`, inatteignable (ADR-074). Elle imposait aussi une consommation de 50 mana/s par fonderie, jugée trop élevée (ADR-085). Le développeur a demandé : « change le nom de recette vers SmeltIron ».

## Décision
La seule recette de fonte de `IronOre` est `SmeltIron` (1 s, 10 mana/s). `Raffinage` n'était référencée que pour `IronOre` (aucune autre machine ni autre minerai) : la ligne est supprimée, et toute référence au nom est remplacée par `SmeltIron`. Aucune autre recette n'est modifiée.

## Réalisation
- `DT_Basic_Recipe` (`/Game/Structure`) : ligne `Raffinage` supprimée. Lignes après : `SmeltIron` (IronOre → IronIngot, 1 s), `SmeltCopper` (CopperOre → CopperIngot, 1 s), `CutStone` (2 s), `MakePlank` (2 s). Avant : 5 lignes, dont `Raffinage` (0,2 s).
- `BP_Furnace.Recipes` : `[Raffinage, SmeltIron, SmeltCopper]` devient `[SmeltIron, SmeltCopper]`.
- `BP_IO_Factory.Recipes` : `[Raffinage]` devient `[SmeltIron]` ; l'instance posée dans `Lvl_FirstPerson` a suivi la valeur par défaut (niveau sauvegardé).
- Recherche de texte `Raffinage` dans les 70 assets (Blueprints, DataTables, widgets, niveau) : 0 occurrence restante ; `WBP_IO_Factory` et `Set focus recipe` ne contenaient aucun littéral `Raffinage` (la recette est déduite de l'item d'entrée), donc aucun nom de ligne introuvable.
- Anciennes sauvegardes : la clé `Recipe` = `Raffinage` écrite par `GetSaveData` est informative et n'est pas relue au chargement (ADR-093, `ApplySaveData` appelle `Set focus recipe`), donc aucun plantage ni ligne introuvable.
- Compilation et sauvegarde : `DT_Basic_Recipe`, `BP_Furnace`, `BP_IO_Factory`, `Lvl_FirstPerson` : 0 erreur, 0 avertissement.
- Effet mana : la fonderie sur fer consomme 10 mana/s (1 s par craft) au lieu de 50 ; la demande réelle est max(20, consommation + marge 10) = 20 mana/s.
- Non testé en jeu : vérifier qu'une fonderie fond le fer en 1 s et affiche `Consommation : 10.0 mana/s`, et charger une ancienne sauvegarde.
