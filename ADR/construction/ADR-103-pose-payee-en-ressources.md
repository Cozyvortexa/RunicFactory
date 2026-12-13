# ADR-103 — La pose se paie en ressources

- **Statut** : implémenté ; arrêt de la pose sans ressources et remboursement à la démolition validés en jeu le 2026-12-13
- **Date** : 2026-12-13
- **Fonctionnalité** : construction (`ADR/construction/`)
- **Tâches roadmap** : M07
- **Complète** : ADR-087 (reste à faire, points 1 à 3) ; change la source de coût d'ADR-047 et le remboursement d'ADR-051

## Contexte
Le GDD dit que le joueur pose une construction dès qu'il possède les ressources nécessaires. `DT_BuildCosts` donnait déjà les coûts, mais la pose consommait encore l'objet-bâtiment de l'inventaire. Le développeur a autorisé la modification de `BP_FirstPersonCharacter`.

## Décision
- La pose consomme les ressources de `DT_BuildCosts`, plus l'objet-bâtiment.
- Un bâtiment sans ligne dans `DT_BuildCosts` garde l'ancien comportement (il consomme son objet).
- La démolition rend les ressources, aux coûts actuels de la table. Livré en même temps que la consommation, sinon démolir permettrait de dupliquer.
- Les valeurs d'équilibrage de `DT_BuildCosts` ne sont pas modifiées.

## Réalisation
- `BP_FirstPersonCharacter`
  - Nouvelles fonctions `GetAffordableBuildCount` (nombre de poses payables), `RemoveItemsByName`, `PayBuildCost`, `GetBuildCostText`.
  - Pose : `AvailableBuildCount` vient de `GetAffordableBuildCount` ; rien n'est posé s'il vaut 0 ; `PayBuildCost(BuildItemName, LastPlacementCost)` remplace `RemoveItemAt` (un tapis paie chaque segment) ; le mode pose s'arrête quand on ne peut plus payer.
- `WBP_BuildMenu` : le compteur et l'activation des boutons suivent le nombre de poses payables ; le coût s'affiche sous le nom.
- `BPC_GridPlacer` : nouvelle fonction `GiveBuildingRefund`, appelée par `RefundBuilding`. Le contenu des inventaires du bâtiment est rendu comme avant.
- **Kit de départ, pour les tests** : les bâtiments donnés au `BeginPlay` sont remplacés par 100 de chaque : Stone, Wood, Plank, IronIngot, CopperIngot, IronPlate, CopperCoil, Gear, CutStone. L'OmniStaff reste. Ce kit est provisoire.

## Correctif après test (2026-12-13)
Constaté en jeu : démolir un bâtiment ou un tapis laissait un cube et ne rendait pas les ressources.
Cause : un nœud `Make Inventory Slot` créé par outil a `isEmpty = True` par défaut. `AddItem` refuse alors le contenu, et `GiveOrDrop` se rabat sur une caisse au sol, qui reste vide.
Correctif : `isEmpty = False` sur les deux nœuds de `GiveBuildingRefund` et sur les trois ajouts du kit de départ (CopperCoil, Gear, CutStone), qui n'étaient pas distribués.
À retenir : vérifier `isEmpty` sur tout nouveau `Make Inventory Slot`.

## Limites
- IronPlate, Gear et CopperCoil ne sont pas productibles en partie normale (assembleur, V03). Hors kit de test, le tapis, le générateur de mana et les tapis de tier 2 et 3 sont donc inconstructibles.
- Une partie sauvegardée avant ce changement peut contenir des objets-bâtiments : ils ne sont plus consommés par la pose, et démolir rend des ressources même si le bâtiment n'avait pas été payé ainsi.
- Le coût du tapis (C06) n'est pas revu.

## Reste à faire
Validé en jeu par le développeur : la pose de tapis s'arrête sans ressources, la démolition rend les ressources.
Pas encore rapporté comme testé :
- poser chaque bâtiment : les ressources baissent du montant affiché ;
- tirer un tapis plus long que ce qu'on peut payer : la longueur est bornée ;
- ressources insuffisantes : bouton grisé, rien n'est posé ;
- démolir avec l'inventaire plein : les ressources vont dans la caisse au sol ;
- lisibilité des deux lignes dans le menu à plusieurs résolutions.

Puis : retirer le kit de départ, rendre IronPlate, Gear et CopperCoil productibles ou changer les coûts.
