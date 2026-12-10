# ADR-005 — Calcul du trajet : version simple en L

- **Statut** : Accepté (implémenté)
- **Date** : 2026-12-08

## Contexte

Une fois le départ et l'arrivée connus (ADR-003), il faut choisir les cases par où passe le belt. Deux options ont été étudiées. **Elles ont les mêmes contraintes** :

- on ne se déplace que d'une case à la fois, en X ou en Y, donc les virages font 90° ;
- chaque case doit passer `CanPlace` (dans la grille, pas occupée) ;
- le belt part du port de sortie et arrive au port d'entrée.

| Option | Principe | Coût |
|---|---|---|
| **En L** | On essaie « X puis Y », puis « Y puis X », et on garde le premier trajet valide | Très simple, au plus 1 virage |
| A* / BFS | Plus court chemin qui contourne les obstacles | Plus complexe, plusieurs virages possibles |

## Décision

On part sur **le trajet en L**. Pas besoin d'un système de routage complet pour l'instant.

### Pourquoi il n'y a pas besoin de « case d'amorce »

La première case du belt est la case d'ancrage du port, devant la machine. La dernière est la case d'ancrage du port d'entrée. Une case d'extrémité peut elle-même être un virage : l'objet entre par le côté du port et ressort à 90°. La direction des ports impose donc une seule chose : ne pas repartir **vers** la machine. Or cette case est occupée par la machine, et `CanPlace` refuse déjà le trajet. **La contrainte de direction se résume donc au test `CanPlace`.**

### Implémentation (`BPC_GridPlacer`)

| Fonction | Rôle |
|---|---|
| `AppendStraight(From, To)` | Ajoute à `PathTemp` les cases de `From` (exclu) à `To` (inclus) en ligne droite (`ForLoop` 1..\|dx\|+\|dy\|, pas = signe) |
| `BuildLPath(Start, End, bXFirst)` | Vide `PathTemp`, ajoute `Start`, coin = `(End.X, Start.Y)` si X d'abord, sinon `(Start.X, End.Y)`, puis deux `AppendStraight` |
| `ValidatePathTemp() → bValid` | `CanPlace(cell, 1×1)` sur chaque case, s'arrête au premier échec |
| `ComputeBeltPath(Start, End) → Cells, bValid` | Essaie X d'abord, puis Y d'abord ; renvoie le premier L valide, sinon le second avec `bValid = false` |
| `DrawBeltPath(Cells, bValid, Duration)` | Debug : un `DrawDebugBox` par case, vert si valide, rouge sinon |

### Branchements

- **Tick**, en mode belt avec un départ choisi : aperçu du trajet entre le départ et la case sous le curseur, redessiné à chaque frame (`Duration = 0`).
- **2e clic** (`BeltClick`) : le trajet final est stocké dans `BeltPath`, dessiné 5 s, et le message affiche « trajet en L OK » ou « aucun trajet en L possible ».

## Conséquences

- Au plus un virage au milieu, plus éventuellement un virage sur chaque case d'extrémité. La détection droit / virage (étape 4) se fait avec des voisins virtuels : la machine de départ avant la première case, la machine d'arrivée après la dernière.
- L'aperçu du Tick vise **la case sous le curseur**, pas le port. Quand on survole la machine d'arrivée, l'aperçu est rouge (la case est occupée), mais le clic, lui, se cale sur l'ancre du port.
- Le chemin n'est pas encore construit (pas de spline ni de mesh, aucune case réservée). Ce sera l'étape 4.
- Passer à A* plus tard ne changera que `ComputeBeltPath`.
