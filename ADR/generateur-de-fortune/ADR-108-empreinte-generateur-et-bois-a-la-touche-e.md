# ADR-108 — Empreinte du générateur sur la grille et fin du clic gauche sur les objets interactifs

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-16
- **Fonctionnalité** : générateur de fortune (`ADR/generateur-de-fortune/`)
- **Tâches roadmap** : M16, M13
- **Corrige** : ADR-030, ADR-107

## Contexte
Test du développeur le 16/12 : une fonderie se posait sur le générateur de fortune, et le bois se chargeait en cliquant avec le bâton, et la touche E ne faisait rien sur le générateur (E appelle `DisplayWidget`, que le générateur n'avait pas ; voir ADR-109).

## Décision
- `BP_FortuneGenerator` n'implémentait pas `BPI_GridPlaceable` : le placeur lisait donc une empreinte vide, la pose n'occupait aucune case et rien n'empêchait de poser une machine dessus. Il implémente maintenant l'interface avec une empreinte de 1×1, une hauteur de 1 m, la rotation permise et un décalage de pivot de (0, 0, 50) (le cube de 100 cm est centré sur l'origine).
- `BP_Staff`, événement `Use` : un acteur interactif qui n'est pas un gisement recevait `Interact` au clic gauche (branche « échec du cast » vers `Interact`). Cette branche va maintenant directement à `TransferToMachine`. Le clic gauche ne déclenche plus `Interact` que sur un gisement avec la rune Récolte (ADR-037). E reste la touche d'interaction (`DisplayWidget`).

## Réalisation
- `BP_FortuneGenerator` : fonction `GetPlacementData`, compilée et sauvegardée.
- `BP_Staff` : une liaison modifiée dans l'EventGraph, compilé et sauvegardé.

## Limites
- Les générateurs déjà posés dans une sauvegarde n'ont pas d'entrée dans la grille d'occupation tant que `RebuildOccupancyFromWorld` ne les a pas relus ; à vérifier après un chargement.
- Le clic gauche sur une machine avec la rune Transfert d'énergie n'ouvre plus rien : il ne fait que transférer. Si l'ouverture de l'interface au clic gauche était voulue, elle est perdue.
- Le chargement à la main (`LoadWoodFrom`) a été supprimé par ADR-109.

## Reste à faire
- Test : poser une fonderie sur le générateur (refusé, fantôme rouge) ; clic gauche sur le générateur (rien).
