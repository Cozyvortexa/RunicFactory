# ADR-008 — Construction du belt dans le monde (étape 4)

- **Statut** : Accepté (implémenté ; le visuel droit / virage relève de l'étape 5)
- **Date** : 2026-12-08

## Contexte

Le trajet en L est calculé et validé (ADR-005, ADR-007). Il faut maintenant créer le belt, le relier aux ports et réserver ses cases.

Le C++ d'`ABeltConveyor` a été vérifié. `MoveItemsOnBelt` fait avancer les objets **par distance** le long de `BeltSpline` (`GetTransformAtDistanceAlongSpline`) et considère qu'un objet est au bout à `GetSplineLength()`. **Une spline à plusieurs points fonctionne donc sans modifier le C++.**

## Décision

### `BP_Belt.CreateBeltFromPath(InPort, OutPort, CellCenters)`

Nouvelle fonction. L'ancien `CreateBelt` (lien direct de port à port) **n'est pas modifié** et reste utilisé par l'ancien clic droit.

1. Mémorise `InputPort`, `OutputPort` et `PathCenters`.
2. Si un port implémente `BPI_Port`, appelle `OnPortLinked(Rail = self)` pour récupérer sa position. Le port garde ainsi la référence au belt, comme avant. Sans port (case libre), la position est le centre de la première ou de la dernière case.
3. Spline : `ClearSplinePoints`, puis la position du port d'entrée, le centre de chaque case (**à la hauteur du port d'entrée**, pour garder le belt à plat), et la position du port de sortie. Tous les points passent en **`Linear`**, ce qui donne des angles nets à 90°. Enfin `UpdateSpline`.
4. Le `SplineMesh` unique est **caché** : il ne sait dessiner qu'un segment droit. Le visuel par case viendra à l'étape 5.
5. Appelle `SetMaxItemNbrOnBelt`, qui se base sur la nouvelle longueur de la spline.

### `BPC_GridPlacer.BuildBeltFromPath() → Belt`

Elle est appelée par `BeltClick` au 2e clic, **seulement si le trajet est valide** :

1. Elle convertit `BeltPath` en centres de cases dans le monde (`GetPlacementTransform` 1×1).
2. Elle fait apparaître un `BP_Belt` sur la première case.
3. Elle appelle `CreateBeltFromPath(BeltStartPort, BeltEndPort, centres)`.
4. Elle appelle `Grid.RegisterCells(Belt, case, 1×1)` sur **chaque case** du trajet. Les cases sont alors occupées pour la grille : les trajets suivants contournent le belt, et `RemoveTargeted` sur n'importe quelle case supprime le belt entier.

### Visuel de test temporaire

`BP_Belt` trace sa spline en lignes de debug orange à chaque Tick, tant que `bDebugDrawPath` est vrai (vrai par défaut). Les lignes disparaissent avec le belt. **On mettra cette option à faux quand les meshes de l'étape 5 seront en place.**

## Conséquences

- Les objets suivent le L. `MaxItemNbrOnBelt` dépend de la longueur réelle de la spline.
- **L'objet Belt n'est pas consommé** de l'inventaire. On le fera avec l'étape 5 ou après (1 Belt par case).
- Avertissement qui existait déjà, vu dans le log PIE : `SplineMesh` (statique) ne peut pas être attaché à `Spline` (mobile). Ce composant sera remplacé à l'étape 5, donc on ne le corrige pas ici.
- `MaxItemSize ` (avec une espace à la fin du nom) vaut 0 par défaut et sert de diviseur dans `SetMaxItemNbrOnBelt`. **À vérifier** : risque de division par zéro, qui existait déjà avant.
