# ADR-034 : Liaison des assets d'items dans DT_Items

- **Statut** : implémenté, non vérifié à l'écran
- **Date** : 2026-12-10
- **Fonctionnalité** : Assets d'items
- **Tâches roadmap** : R12 (R01 à R11 pour les assets eux-mêmes)

## Contexte
Les assets d'items sont dans `/Game/Asset/Items` (`SM_Item_<Nom>`, `T_Icon_<Nom>`, `M_Item_<Nom>`). `DT_Items` utilisait encore le mesh Minecraft et aucune icône pour les ressources.

## Décision
Pour chaque ligne de `DT_Items` dont le nom correspond à un `SM_Item_<Nom>`, les colonnes `mesh` et `Icone` pointent vers `SM_Item_<Nom>` et `T_Icon_<Nom>`. Onze items sont liés : Stone, Wood, IronOre, CopperOre, IronIngot, CopperIngot, CutStone, Plank, IronPlate, CopperCoil, Gear. Les noms de lignes ne changent pas. Les lignes `Iron` et `Copper` (doublons de IronOre et CopperOre) n'ont pas d'asset et gardent le mesh Minecraft jusqu'à décision du développeur.

## Conséquences
- Les matériaux `M_Item_*` ne sont pas assignés par la table : à vérifier sur les meshes.
- À contrôler à l'écran : taille sur BP_Belt, orientation, inventaire, hotbar, caisse au sol.
- Décision en attente : supprimer ou conserver `Iron` et `Copper`.
