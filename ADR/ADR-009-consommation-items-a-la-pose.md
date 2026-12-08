# ADR-009 — Consommation des items à la pose (et garde division par zéro)

- **Statut** : implémenté
- **Date** : 2026-12-08
- **Contexte lié** : ADR-004 (belt item de build), ADR-008 (construction du belt)

## Contexte

Poser un bâtiment ou un belt ne retirait aucun item de la hotbar. Ce n'était pas spécifique aux belts.
`BP_FirstPersonCharacter` appelait `GridPlacer.ConfirmPlacement` sans rien faire de son résultat.

Par ailleurs, `BP_Belt.SetMaxItemNbrOnBelt` divisait la longueur de la spline par `MaxItemSize `.
Cette variable a une espace en fin de nom et vaut 0 par défaut, d'où une division par zéro.

## Décision

### Coût de pose calculé par le placer, retrait fait par le personnage

Le GridPlacer ne connaît pas l'inventaire. Il ne fait qu'exposer deux entiers publics (catégorie Placement) :

- `AvailableBuildCount` : la quantité disponible dans le slot actif. Le personnage l'écrit avant chaque clic. Sa valeur par défaut est 9999, ce qui laisse la pose illimitée si personne ne la renseigne.
- `LastPlacementCost` : le nombre d'items consommés par le dernier clic.
  - Il est remis à 0 à l'entrée de `ConfirmPlacement`.
  - Pose normale : il vaut `BoolToInt(PlaceNewActor.bSuccess)`, donc 1 ou 0.
  - Belt : il vaut 0 au premier clic. Au second clic, il vaut `Length(BeltPath)`, c'est-à-dire **1 item par case**.

Côté `BP_FirstPersonCharacter` (clic gauche, branche `bIsPlacing`) :

1. `HotBar_storage.GetItemAt(FocusItemIndex)` → `GridPlacer.AvailableBuildCount = success ? slot.number : 0`
2. `GridPlacer.ConfirmPlacement`
3. Si `LastPlacementCost > 0`, appeler `HotBar_storage.RemoveItemAt(FocusItemIndex, LastPlacementCost)`.
4. Relire le slot. S'il est vide ou invalide : `GridPlacer.CancelPlacement` puis `ClearLastBuild`. La grille se cache et le clic gauche ne relance plus la pose.

`RemoveItemAt` diffuse `OnInventoryChanged`, ce qui rafraîchit la hotbar.

### Belt trop long pour le stock

Dans `BeltClick`, la construction ne se fait que si `Length(BeltPath) <= AvailableBuildCount`.
Sinon, un message rouge s'affiche : « Belt : pas assez de tapis dans la hotbar, requis : N ». Rien n'est construit et le coût reste à 0.

### Division par zéro

Dans `SetMaxItemNbrOnBelt` :

`MaxItemNbrOnBelt = Max(1, Floor(SplineLength / (MaxItemSize > 0 ? MaxItemSize : 118.6)))`

118.6 correspond à `ItemSpacing` dans le C++ (`ABeltConveyor`), qui n'est pas exposé aux Blueprints.
Un belt peut donc toujours porter au moins un item.

## Conséquences

- La règle s'applique à tous les builds (stockage, machines, belts), et pas seulement aux tapis.
- Le placer reste indépendant de l'inventaire. Un autre appelant, comme une IA ou un mode créatif, peut ignorer `AvailableBuildCount`.
- L'aperçu du belt ne passe pas en rouge quand le stock est insuffisant. Le refus n'arrive qu'au second clic.
- Le nom `MaxItemSize ` avec son espace finale n'a pas été renommé, pour ne pas casser d'autres références. Le renommer reste à prévoir.
