# ADR-001 — Un belt = un acteur qui suit un chemin de cases

- **Statut** : Accepté
- **Date** : 2026-12-08
- **Contexte projet** : RunicFactory (UE5), `BP_Belt` (parent C++ `ABeltConveyor`), `BP_BuildGrid`, `BPC_GridPlacer`

## Contexte

`BP_Belt.CreateBelt` relie aujourd'hui deux ports par une ligne droite : 2 points de spline et un `SplineMesh` étiré, sans lien avec la grille. On veut des belts posés sur la grille, avec des virages à 90° et reliés aux machines.

## Options étudiées

1. **Un acteur par case** (segment 1×1 `BPI_GridPlaceable`, chaînage de segment à segment).
2. **Un acteur par liaison**, dont la spline passe par le centre de chaque case du trajet.

## Décision

Option 2. Un seul `BP_Belt` par liaison port → port. Sa spline (en mode `Linear`) passe par le centre des cases. Le visuel utilise une instance (droit ou virage) par case, dans l'`InstancedStaticMesh` existant.

## Conséquences

- On réutilise le déplacement des objets le long de la spline dans `ABeltConveyor`. **À vérifier** : le C++ doit avancer par distance sur la spline, pas entre deux points fixes.
- Toutes les cases du trajet sont enregistrées dans `BP_BuildGrid.Occupied` et pointent vers le même acteur. `UnregisterActor` libère donc le belt en une fois.
- Pas de fusion ni de séparation (split) de belts pour l'instance. Si on en a besoin plus tard, on rouvrira cette décision.
