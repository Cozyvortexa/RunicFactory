# ADR-126 — Débit réel des tapis : retrait en bout de tapis sans perte d'attente

- **Statut** : implémenté ; mesuré en PIE sur tapis -> BP_BasicStorage (tiers 1 et 2 conformes, tier 3 à 7,5/s au lieu de 8)
- **Date** : 2026-12-16
- **Fonctionnalité** : convoyeurs
- **Tâches roadmap** : M11
- **Complète** : ADR-086 (voir aussi ADR-043, ADR-090)

## Contexte
Le GDD demande 2 / 4 / 8 objets/s aux tiers 1 / 2 / 3. Les vitesses étaient bonnes, mais le puits interroge son port d'entrée toutes les 0,2 s (timer « Get item » de BP_BasicStorage et de BP_IO_Factory), et l'objet de tête, une fois arrivé, bloque les suivants jusqu'au retrait. Chaque attente était donc perdue : la période était arrondie au pas de 0,2 s (0,6 s au tier 1, 0,4 s au tier 2, 0,2 s au tier 3).

## Décision
Deux changements, en Blueprint uniquement (aucun C++ modifié) :
1. Interroger le port d'entrée plus souvent : 0,2 s -> 0,05 s.
2. Dans BP_Belt, mémoriser le temps d'attente de l'objet de tête et, juste après son retrait, rattraper ce temps (plafonné à 0,07 s) par un appel à `MoveItemsOnBelt`. Le plafond évite un saut visible après un long blocage.

## Réalisation
- `/Game/Blueprint/BP_Belt` : variable `HeadWait` (float). EventGraph, Tick, après `TryTransferToNextBelt` : `HeadWait = itemIndexToAchieveTheEnd >= 0 ? HeadWait + DeltaSeconds : 0`. Fonction `RemoveLastItemFromBelt`, après la remise à -1 de l'index : `MoveItemsOnBelt(min(HeadWait, 0.07))` puis `HeadWait = 0`. BP_Belt_Tier2/Tier3 non édités.
- `/Game/Blueprint/BP_BasicStorage`, EventGraph : timer « Get item » 0,2 -> 0,05 s.
- `/Game/Blueprint/Factory/BP_IO_Factory`, EventGraph : timer « Get item » 0,2 -> 0,05 s. Le timer « Push Item » (0,2 s) n'est pas modifié.
- Les trois Blueprints sont compilés (UpToDate) et sauvegardés.

### Protocole de mesure
PIE à 60 i/s, trois montages simultanés : BP_Belt (tier fixé par `SetBeltTier` 1, 2, 3 ; chemin créé par `CreateBeltFromPath`, spline de 1606 uu ; `MaxItemNbrOnBelt` = 17) -> port d'entrée d'un BP_BasicStorage. Source idéale : un script remplit le tapis par `AddItemOnBelt` à chaque frame, donc aucune machine productrice ne limite la mesure. 15 s de mise en régime, puis comptage sur 40 s de temps de jeu. Même script avant et après. Acteurs de test retirés ensuite, niveau non sauvegardé.

### Résultats (vérifiés)

| Tier | Cible | Avant | Après |
|---|---|---|---|
| 1 | 2/s | 67 en 40,02 s = 1,674/s | 80 en 40,00 s = **2,000/s** |
| 2 | 4/s | 100 en 40,02 s = 2,499/s | 160 en 40,00 s = **4,000/s** |
| 3 | 8/s | 200 en 40,02 s = 4,998/s | 300 en 40,00 s = **7,500/s** |

- Ni perte ni duplication sur ces passages : pour chaque tier, objets injectés - 17 (restés sur le tapis) = objets dans l'inventaire. Après correctif : 114 - 17 = 97, 224 - 17 = 207, 417 - 17 = 400.
- Destination qui refuse (inventaire réinitialisé à 0 slot après la mesure, 1 s de marge puis 8 s d'observation) : 0 objet retiré ou réinjecté sur les trois tiers, le tapis reste plein et bloque.
- Les deux fichiers de `Saved/SaveGames` ont la même taille et la même date de modification avant et après (autosave arrêté pendant les Play).

## Limites
- Tier 3 : 7,5/s, soit 6 % sous la cible. Hypothèse non vérifiée : à 60 i/s la période visée (7,5 frames) est proche de la granularité frame + timer, et le plafond de rattrapage ou le retard d'une frame des objets suiveurs (`MoveItemsOnBelt` les traite de l'arrière vers l'avant) en perd une partie.
- Mesuré uniquement à 60 i/s. À plus bas framerate le débit peut baisser (le rattrapage est plafonné à 0,07 s) ; non mesuré.
- Le rattrapage avance aussi les objets non bloqués du tapis, d'au plus 0,07 s de trajet (environ 17 uu au tier 1, 66 uu au tier 3). Le rendu n'a pas été contrôlé visuellement.

## Reste à faire
- Non testé en jeu : BP_IO_Factory (fonderie, scierie, forge...) comme destination. Seul le réglage du timer y est fait et compilé.
- Non testé : chaîne de plusieurs tapis, virages en L, sauvegarde/chargement avec ce correctif, grand nombre de ports (le polling des puits modifiés est 4 fois plus fréquent, coût non mesuré).
- Côté source, « Push Item » reste à 0,2 s : une machine productrice peut plafonner vers 5/s ou moins, ce qui compte pour les tiers 2-3. Non mesuré.
- Si 8/s exact est voulu au tier 3 : faire le report du temps d'attente en C++ dans `MoveItemsOnBelt`, ou passer le retrait en événementiel.
- Constaté, non modifié : `RemoveLastItemFromBelt` renvoie toujours `Succes = false` (pin de retour non câblé).
- Fichier temporaire de diagnostic laissé dans `Saved/Temp/m11_io.copy`, supprimable.
