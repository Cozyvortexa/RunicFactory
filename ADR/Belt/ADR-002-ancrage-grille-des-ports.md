# ADR-002 — Ancrage des ports sur la grille (`GetGridAnchor`)

- **Statut** : Accepté (implémenté)
- **Date** : 2026-12-08

## Contexte

Pour qu'un belt démarre ou arrive sur un port, il faut savoir **quelle case** se trouve devant le port et **dans quelle direction** il pointe. Les ports sont des ChildActor placés à la main dans chaque machine. Par exemple : `BP_Extractor` a sa sortie à (80, 0) ; `BP_IO_Factory` a son entrée à (0, 70) et sa sortie à (0, -70). Leur rotation n'est pas fiable : les deux ports de l'IO_Factory ont une rotation de 0.

## Décision

On ajoute une fonction pure `GetGridAnchor → (Cell: IntPoint, Dir: int, bValid: bool)` dans **`BP_BasePort`**, donc héritée par l'Input et l'Output. On ne la met pas dans `BPI_Port`.

- **Dir** : l'axe dominant du vecteur machine → port (`GetParentActor`). Convention : `0 = +X`, `1 = +Y`, `2 = -X`, `3 = -Y`, ce qui correspond à `Yaw = Dir × 90`, comme dans `GetPlacementTransform`.
- **Cell** : `Grid.WorldToCell(PortLocation + DirVec × 25)`. On pousse de 25 uu vers l'extérieur pour tomber franchement dans la case voisine.
- **bValid** : la grille et la machine parente existent.

## Pourquoi pas dans l'interface `BPI_Port`

Tous les ports héritent déjà de `BP_BasePort`. Mettre la fonction dans l'interface obligerait à l'implémenter deux fois, sans rien y gagner. On la déplacera dans l'interface si un port qui n'hérite pas de `BP_BasePort` apparaît un jour.

## Conséquences et règles à respecter

- **Règle de level design** : un port doit être placé **au-delà du bord** de l'empreinte de sa machine, à plus de `CellSize/2 - 25` = 25 uu du bord. Les machines actuelles respectent cette règle.
- La direction ne dépend pas de la rotation du port, seulement de sa position. Elle suit donc automatiquement la rotation de la machine sur la grille.
