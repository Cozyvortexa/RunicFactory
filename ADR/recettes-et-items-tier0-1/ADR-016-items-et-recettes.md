# ADR-016 — Items et recettes des tiers 0 et 1 (données)

- **Statut** : implémenté
- **Date** : 2026-12-10
- **Fonctionnalité** : items et recettes des tiers 0 et 1 (`ADR/recettes-et-items-tier0-1/`)
- **Tâches roadmap** : M13, M14 (partie données)
- **Contexte lié** : ADR-013 (normalisation de DT_Items)

## Contexte

`DT_Items` ne contient que des items de test et `IronIngot`. `DT_Basic_Recipe` n'a qu'une recette (`Raffinage`).
Les tiers 0 et 1 du GDD demandent pierre, planches, minerais, lingots et pierre taillée.

## Décision

### Items ajoutés dans `DT_Items`
`Stone`, `Plank`, `IronOre`, `CopperOre`, `CopperIngot`, `CutStone`, `Wood`.
Tous : `ItemType` Resource, pile de 100, mesh provisoire `/Game/Asset/Minecraft.Minecraft`, sans icône.

### Recettes ajoutées dans `DT_Basic_Recipe`
Une seule entrée et une seule sortie, 1 pour 1, comme le permet `Struct_Basic_Recipe` :

| Ligne | Ingrédient | Résultat | Durée | Machine |
| --- | --- | --- | --- | --- |
| SmeltIron | IronOre | IronIngot | 1 s | fonderie |
| SmeltCopper | CopperOre | CopperIngot | 1 s | fonderie |
| CutStone | Stone | CutStone | 2 s | forge |
| MakePlank | Wood | Plank | 2 s | forge |

Les lignes existantes (`Raffinage`, `Iron`, `Cooper`, `Item2`, `OmniStaff`, `Storage`, `Belt`, `IronIngot`) ne sont ni renommées ni supprimées.

## Hors périmètre

Les recettes à plusieurs ingrédients (plaques de fer, bobines de cuivre, engrenages, composants avancés) exigent de faire évoluer `Struct_Basic_Recipe`. C'est une tâche suivante.
La table ne dit pas quelle machine exécute quelle recette : la colonne « Machine » ci-dessus est indicative.

## Vérification

`DT_Items` : 14 lignes (7 ajoutées). `DT_Basic_Recipe` : 5 lignes (4 ajoutées). Aucune ligne existante modifiée.

## Conséquences

- Les objectifs de livraison des tiers 0 et 1 deviennent représentables en données.
- Le mesh partagé `Minecraft` reste une dette.
