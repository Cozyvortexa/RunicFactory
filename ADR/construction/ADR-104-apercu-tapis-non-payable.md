# ADR-104 — Tapis trop long : le montrer avant le clic

- **Statut** : implémenté, retour avant le clic validé en jeu le 2026-12-13
- **Date** : 2026-12-13
- **Fonctionnalité** : construction (`ADR/construction/`)
- **Tâches roadmap** : M07
- **Complète** : ADR-103

## Contexte
Au test, rien n'indiquait qu'un tracé de tapis dépassait ce que le joueur pouvait payer. Le clic de confirmation effaçait alors le point de départ.

## Décision
- L'aperçu devient rouge quand le tracé est impossible **ou** plus long que le nombre de tapis payables, avec le nombre requis et le nombre payable à l'écran.
- Un clic sur un tracé refusé (trop long, ou aucun trajet en L) garde le point de départ : le joueur raccourcit et reclique.

## Réalisation
`/Game/Blueprint/Grid/BPC_GridPlacer` :
- `EventGraph` (Tick) : couleur de `DrawBeltPath` = trajet valide et longueur ≤ `AvailableBuildCount` ; message `Print String` (clé `BeltCost`) si trop long.
- `BeltClick` : même règle pour le tracé affiché au clic (durée 0,5 s au lieu de 5 s) ; en cas de refus, `bHasBeltStart` est remis à vrai et `bBeltEndpointsReady` à faux.

## Limites
- `AvailableBuildCount` est calculé au clic de départ ; il n'est pas recalculé pendant le tracé.
- Si la fin s'accroche à un port de machine, le trajet final peut différer de l'aperçu.
- Le message est un `Print String` de développement, invisible dans une version Shipping. Un message dans le HUD reste à faire.

## Reste à faire
Le développeur a validé le retour utilisateur. Cas détaillés, non rapportés un par un : tracer un tapis trop long (rouge et message), cliquer (le départ reste), raccourcir (vert), cliquer (posé et payé) ; vérifier que l'annulation fonctionne toujours.
