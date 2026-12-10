# ADR-006 — Annulation par étape et reprise de la pose

- **Statut** : Accepté (implémenté)
- **Date** : 2026-12-08
- **Suite** : retours du premier test des étapes 1 et 2

## Contexte

Le premier test en jeu a montré deux problèmes :

1. **Erreurs « Accessed None » dans `GetGridAnchor` à la fermeture du PIE.** Pendant la destruction du monde, un port peut ne plus avoir de machine parente (`GetParentActor` = None). Or les nœuds de calcul purs étaient évalués avant que `bValid` soit testé.
2. **Après un clic droit, impossible de réafficher la grille** sans changer d'objet dans la hotbar. `CancelPlacement` quitte complètement la pose, et un clic gauche avec un bâtiment en main (donc `ObjectInHand` vide) ne faisait rien. Les machines avaient le même problème.

## Décisions

### 1. `GetGridAnchor` sécurisé

Un `Branch` sur `IsValid(Grid) AND IsValid(ParentActor)` est placé avant le retour. Le cas invalide sort par un second Return Node (`bValid = false`, `Dir = -1`), qui ne lit aucune position. Les nœuds de calcul ne sont donc plus évalués quand la machine n'existe pas.

### 2. Annulation par étape (`CancelStep`)

Le clic droit du personnage appelle maintenant `GridPlacer.CancelStep` au lieu de `CancelPlacement` :

- en mode belt **avec un départ choisi** : on oublie seulement le départ (« Belt : depart annule ») et on reste en mode belt ;
- sinon : `CancelPlacement`, avec le comportement habituel.

`CancelPlacement` reste l'annulation complète. C'est elle qu'utilise le changement d'objet dans la hotbar.

### 3. Reprise de la pose (`LastBuildClass`, `ResumePlacement`, `ClearLastBuild`)

- `StartPlacement` mémorise la classe demandée dans `LastBuildClass`, pour les machines comme pour les belts.
- Un clic gauche hors pose, avec `ObjectInHand` invalide (donc un bâtiment en main), appelle `ResumePlacement`, qui relance `StartPlacement(LastBuildClass)`.
- Changer d'objet dans la hotbar appelle d'abord `ClearLastBuild`. On ne reprend donc jamais un bâtiment qui n'est plus en main.

## Conséquences

- Avec un belt : clic droit = annule le départ, puis clic droit = quitte le mode, puis clic gauche = réaffiche la grille.
- Avec une machine : clic droit = quitte la pose, puis clic gauche = la relance.
- L'ancien nœud `CancelPlacement` du clic droit est maintenant débranché dans le graphe du personnage. On peut le supprimer.
