# ADR-003 — Mode de pose des belts dans `BPC_GridPlacer`

- **Statut** : Accepté (implémenté jusqu'à la saisie des extrémités ; le calcul du trajet relève de l'ADR-005)
- **Date** : 2026-12-08
- **Amendé par** : ADR-004 (les entrées passent par le flux de build générique)

## Contexte

La pose des machines passe par `BPC_GridPlacer` : fantôme, rotation, `ConfirmPlacement`. Les belts ont besoin d'un mode de pose en deux clics, de A vers B.

## Décision

Le mode belt est ajouté **dans le même composant** `BPC_GridPlacer`. On ne crée pas de composant séparé : la grille, le curseur et l'état `bIsPlacing` sont partagés, et un seul mode est actif à la fois.

### Ajouts (catégorie « Belt »)

| Élément | Rôle |
|---|---|
| `bBeltMode`, `bHasBeltStart`, `bBeltEndpointsReady` | État du mode |
| `BeltStartPort/Cell/Dir`, `BeltEndPort/Cell/Dir` | Extrémités saisies (`Dir = -1` si case libre) |
| `StartBeltPlacement()` | Annule une pose en cours, affiche la grille, met `bBeltMode` et `bIsPlacing` à vrai |
| `CancelBeltPlacement()` | Réinitialise l'état, met `bIsPlacing` à faux, cache la grille |
| `FindBeltPort(bWantOutput)` | Case sous le curseur, puis premier port du bon type dont la machine occupe cette case **ou** dont l'ancre est cette case |
| `BeltClick() → bEndpointsReady` | 1er clic : départ (port de sortie ou case libre). 2e clic : arrivée (port d'entrée ou case libre), puis remise à zéro du départ pour enchaîner un nouveau belt |

### Règles

- Le départ se fait de préférence sur un **OutputPort**, l'arrivée sur un **InputPort**. Une case libre est acceptée.
- Si la machine visée a plusieurs ports du même type, on prend **le premier trouvé**. C'est une limite connue.
- En mode belt, le Tick **ne** lance **pas** `UpdateGhost`, car il n'y a pas de fantôme de machine. La prévisualisation du belt viendra avec l'étape 3.

## Conséquences

- `FindBeltPort` parcourt tous les `BP_BasePort` avec `GetAllActorsOfClass` à chaque clic. C'est acceptable au clic, mais **pas à chaque frame**. Pour un survol à chaque Tick, il faudra un index port → case dans `BP_BuildGrid`.
- `bBeltEndpointsReady` reste à vrai après le 2e clic. C'est le point d'accroche de l'étape 3.
