# ADR-105 — L'extracteur se pose sur un gisement

- **Statut** : validé en jeu le 2026-12-13
- **Date** : 2026-12-13
- **Fonctionnalité** : machines posables (`ADR/machines-posables/`)
- **Tâches roadmap** : M12, M25
- **Complète** : ADR-023, ADR-058 ; change pour l'extracteur le mana de départ d'ADR-075

## Contexte
L'extracteur se posait n'importe où et produisait toujours du minerai de fer. Le GDD dit qu'il extrait une ressource d'un gisement ; la roadmap (M25) demande en plus de laisser de la place pour miner à la main.

## Décision
- L'extracteur ne se pose que sur une case dont le centre est sur un gisement (`BP_MinableArea`).
- Un gisement accepte `MaxExtractors` extracteurs, **1 par défaut**, réglable sur chaque gisement du niveau. Le reste de sa surface reste libre pour le minage manuel.
- L'extracteur produit la ressource du gisement (`ItemGiveWhenMine`).

La valeur 1 est un choix de réalisation, pas une règle du GDD.
- Après les tests, à la demande du développeur : l'extracteur démarre avec **0 mana** (au lieu de 100). Il faut l'alimenter (pylône, générateur de fortune ou rune Transfert d'énergie).

## Réalisation
- `BP_Extractor` : valeur par défaut `ManaStorage = 0`. Les autres machines ont ensuite été mises à 0 elles aussi (ADR-106).
- `BP_MinableArea` : variables `MaxExtractors` et `SlotCountTemp` ; fonctions `CoversLocation` (position au-dessus du cube `Area`) et `HasFreeExtractorSlot` (ignore le fantôme de pose).
- `BPC_GridPlacer` : fonction `CanPlaceExtractorAt`. `UpdateGhost` l'applique si la classe posée dérive de `BP_Extractor` ; le résultat passe par `bCanPlaceHere`, donc couleur du fantôme et clic de confirmation. La raison du refus s'affiche (`Print String`, clé `ExtractorRule`).
- `BP_Extractor` : fonction `SyncDepositItem`, appelée par `EnsureStorageItem` avant chaque incrément. Elle n'est pas faite au `BeginPlay` car `PlaceNewActor` crée l'acteur à l'origine puis le déplace. Elle garde la quantité stockée.

## Limites
- Un extracteur déjà placé hors gisement (dont celui posé à la main dans `Lvl_FirstPerson`, en -720, -995) continue de produire du fer : la règle ne porte que sur la pose.
- Avant sa première extraction, un extracteur sur un gisement de cuivre porte encore « IronOre » avec une quantité nulle ; sans mana, il le reste.
- Les sauvegardes antérieures ne sont pas vérifiées.
- Le message de refus est un `Print String` de développement, invisible en version Shipping.
- Seuls deux gisements existent dans le niveau (fer et cuivre).

## Tests
La règle de pose a été testée en jeu par le développeur : tous les tests proposés passent.
Pas encore testé : le mana de départ à 0 (changé ensuite), la sauvegarde et le chargement.

## Reste à faire
- poser un extracteur : il ne produit rien tant qu'il n'est pas alimenté, puis démarre ;
- sauvegarder et charger.
