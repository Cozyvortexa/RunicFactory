# ADR-013 — Normalisation de DT_Items : IronIngot et piles à 100

- **Statut** : implémenté
- **Date** : 2026-12-10
- **Fonctionnalité** : items et données (`ADR/items-et-donnees/`)
- **Tâches roadmap** : C04, C07

## Contexte

`DT_Items` (`/Game/Structure/Storage/DT_Items`) contenait des items de test : `Iron`, `Cooper`, `Item2`, `OmniStaff`, `Storage`, `Belt`.
`Item2` avait une pile de 10, alors que le GDD fixe des piles de 100 pour toutes les ressources.
`Item2` était le résultat de la recette `Raffinage` (fer vers `Item2`) sans nom parlant.

## Décision

- Ajout de la ligne `IronIngot` (ressource, pile de 100, mesh provisoire `Minecraft`).
- La recette `Raffinage` de `DT_Basic_Recipe` produit désormais `IronIngot`.
- `Item2` est supprimé de `DT_Items` (accord du développeur, 2026-12-10) : plus rien ne le référençait.
- `Cooper` n'est pas renommé en `Copper` : le nom est aussi écrit dans `BP_MinableArea2` (propriété `ItemGiveWhenMine`) dans `Lvl_FirstPerson`. Un renommage doit toucher la table et le niveau ensemble.

## Conséquences

- Toutes les ressources ont une pile de 100.
- `Cooper` renommé en `Copper` par le développeur ; l'acteur `BP_MinableArea2` du niveau a été aligné (propriété `ItemGiveWhenMine`), niveau non sauvegardé.
- Dette restante : remplacer le mesh `Minecraft` partagé par des meshes propres.
