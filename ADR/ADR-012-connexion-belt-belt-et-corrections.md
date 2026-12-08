# ADR-012 — Connexion tapis → tapis active, hauteur des items, accrochage au départ

- **Statut** : implémenté (C++ recompilé par Live Coding)
- **Date** : 2026-12-08
- **Contexte lié** : ADR-010 (connexion préparée), ADR-011 (visuel)

## Problèmes constatés en test

1. La connexion tapis → tapis ne fonctionnait pas, pour trois raisons :
   - `ConnectToBelt` n'était jamais appelée ;
   - rien n'appelait `TryTransferToNextBelt` dans le Tick ;
   - le C++ `ReceiveItem` conservait la `distance` que l'item avait parcourue sur le tapis précédent. L'item arrivait donc « déjà au bout » du tapis suivant.
2. Sur un tapis qui finit sur une case vide, le dernier point de la spline était au niveau du sol (Z de la case). Le premier item plongeait dans le sol, puis les suivants restaient bloqués derrière lui.
3. Il y avait un léger accrochage au début du tapis. Les items sont créés à `GetActorTransform()` (centre de la première case, au sol), puis rejoints sur la spline au tick suivant.

## Décisions

### C++ (`ABeltConveyor.cpp`)

- `ReceiveItem` :
  - refuse l'item si un autre item est à moins de `ItemSpacing` du début (entrée occupée) ;
  - sinon, remet `beltItem.distance = 0`.
- `TransferItem` :
  - corrige le test de borne (`itemIndex >= Num()` au lieu de `Num() < itemIndex`) ;
  - vérifie que `receiver` n'est pas nul.

Seul le .cpp change : Live Coding suffit, sans redémarrer l'éditeur.

### BP_Belt

- **Tick** : `MoveItemsOnBelt` → `TryTransferToNextBelt` → debug.
- **`CreateBeltFromPath`** :
  - sans port d'entrée, `InputPos` = centre de la case + (0, 0, 55), soit la hauteur des ports ;
  - sans port de sortie, `OutputPos` = centre de la dernière case au Z de `InputPos`. La spline est donc toujours horizontale, à la hauteur de la gouttière.
  - `SetActorLocation(InputPos)` avant de reconstruire la spline : les items sont créés directement au point de départ (correctif de l'accrochage).
- **`ConnectToBelt(Other)`** fait maintenant, dans l'ordre :
  - colle le dernier point de la spline sur le premier point de l'autre tapis ;
  - met `OutputPos` à jour ;
  - calcule la direction d entre les deux cases ;
  - règle `EndPortDir = opposé(d)` sur lui-même et `StartPortDir = d` sur l'autre ;
  - met `bSkipStartSupport = true` sur l'autre ;
  - reconstruit les visuels des deux tapis.

  Les coudes s'orientent ainsi vers le tapis voisin, et la jonction n'a qu'un seul support : celui de la sortie du tapis amont.
- **`BuildPipeVisuals`** : sur la première case, le support d'entrée n'est pas posé si `bSkipStartSupport` vaut vrai.

### BPC_GridPlacer : liaison automatique à la pose

`BuildBeltFromPath` appelle `AutoLinkBelt(NewBelt)` après l'enregistrement des cases.

- **Fin du nouveau tapis** (s'il n'y a pas de port de sortie) : `FindNeighborBelt(dernière case, bWantStart=true)` cherche, parmi les 4 cases voisines, un tapis dont la **première** case est cette voisine. Ce tapis doit avoir une entrée libre : pas de port d'entrée, et pas déjà alimenté (`bSkipStartSupport` faux). Si on le trouve : `NewBelt.ConnectToBelt(lui)`.
- **Début du nouveau tapis** (s'il n'y a pas de port d'entrée) : même recherche avec `bWantStart=false`. On cherche un tapis dont la **dernière** case est voisine et dont la sortie est libre (ni `OutputPort` ni `NextBelt`). Si on le trouve : `lui.ConnectToBelt(NewBelt)`.

La recherche se fait en deux temps (cast valide, puis contrôles) pour ne jamais lire de propriétés sur un acteur nul.
Un message « Belt : relié au tapis suivant / précédent » confirme la liaison.

**Utilisation** : il faut terminer le nouveau tapis sur la case juste avant le début de l'autre, ou le commencer sur la case juste après sa fin. Cliquer **sur** une case déjà occupée par un tapis reste refusé (aperçu rouge).

## Limites

- Pas de fusion (deux tapis qui alimentent le même), ni de séparation.
- Le tapis aval ne connaît pas son tapis amont. Si l'amont est supprimé, `bSkipStartSupport` reste vrai sur l'aval, et il lui manque donc un support.
- Les tapis déjà posés avant cette version gardent leur ancienne spline (au sol s'ils n'ont pas de port). Il faut les reposer.
