# ADR-128 — Laveuse mécanique (machine de tier 1)

- **Statut** : implémenté, vérifié en Play par script (à confirmer à la main)
- **Date** : 2026-12-16
- **Fonctionnalité** : machines de tier 1 (`ADR/machines/`)
- **Tâches roadmap** : M13
- **Complète** : ADR-033, ADR-087, ADR-101, ADR-103, ADR-127

## Contexte

Le GDD prévoit une laveuse mécanique au tier 1 : elle lave et tamise les débris, 1 item/s, 10 mana/s, stockage de mana 100 (mêmes chiffres que la fonderie). Il ne donne aucune recette. Elle n'existait pas dans le projet.

## Décision

- Enfant de `BP_IO_Factory`, comme `BP_Furnace` et `BP_Sawmill`. Aucune logique ni graphe ajouté.
- **Recette provisoire**, choisie faute de recette dans le GDD : 1 `Stone` → 1 `Gravel` (Gravier), 1 s, 10 mana par fabrication. À remplacer quand les « débris » seront définis.
- Coût de pose identique à la fonderie (Stone x10), catégorie Production.
- Mesh cube hérité ; `Gravel` réutilise le mesh et l'icône de `Stone`.

## Réalisation

| Asset | Changement |
|---|---|
| `/Game/Blueprint/Factory/BP_Washer` | créé, parent `BP_IO_Factory`, `Recipes` = `WashStone` ; le reste hérité (mana max 100, `bRequiresMana`, coût 10 par craft, `Speed` 1) |
| `/Game/Structure/DT_Basic_Recipe` | ligne `WashStone` |
| `/Game/Structure/Storage/DT_Items` | lignes `Washer` (Building) et `Gravel` (Resource, pile de 100) |
| `/Game/Structure/Storage/DT_BuildCosts` | ligne `Washer` : Production, Stone x10 |
| `/Game/Blueprint/Factory/BP_FortuneGenerator` | `MachineNames` : `BP_Washer_C` → « Laveuse » |
| `/Game/Widgets/Factory/WBP_IO_Factory` | `ItemLabels` : `Gravel` → « Gravier » |

Les lignes existantes des trois tables ont été comparées avant/après : valeurs identiques. Tous les assets sont compilés (Blueprints) et sauvegardés.

Rien à modifier pour le menu B, la sauvegarde ou la démolition : ces systèmes lisent `DT_Items`, `DT_BuildCosts` ou l'interface `SaveableActor`. Une recherche des noms et classes de la scierie et de la fonderie dans `Content`, `Source` et `Config` n'a montré aucune liste blanche de classes à compléter (hors `MachineNames`).

### Vérifié

En Play sur `Lvl_FirstPerson`, par appels Python, acteurs de test créés dans le monde PIE, autosave arrêtée :

| Essai | Résultat |
|---|---|
| `WBP_BuildMenu` créé, entrées lues | `Washer` sous l'en-tête « Production », entrée active |
| `GetAffordableBuildCount` / `GetBuildCostText` | 10 poses payables avec 100 Stone ; texte « Stone x10 » |
| Ports et encombrement comparés à `BP_Sawmill` | identiques (entrée 0, 70, 35 ; sortie 0, -70, 35 ; demi-étendue 50) |
| 5 Stone en entrée, mana 0, sans réseau | reste inactive, rien de fabriqué |
| Ajout d'un `BP_ManaGenerator` et d'un `BP_ManaPylon` à portée | mana reçue par le réseau, état « en cours », Stone transformée en Gravel (les 5) |
| `BP_FortuneGenerator` posé à côté | `TargetMachine` = la laveuse ; libellé « Laveuse » présent dans `MachineNames` |
| `SaveToSlot` (slot temporaire), laveuse détruite, `LoadFromSlot` | laveuse recréée à la même position, 5 Gravel en sortie, mana 100 |
| `SaveToSlot` avec 7 Stone en entrée et 3 Gravel en sortie, contenu effacé, `LoadFromSlot` | 7 Stone et 3 Gravel restaurés |
| `BPC_GridPlacer.RefundBuilding` sur cette laveuse | inventaire : +17 Stone (10 de coût + 7 en entrée), +3 Gravel |

`Autosave_0.sav` (6086 octets) et `Manuel.sav` (3253 octets) ont la même taille et le même mtime avant et après. Les slots temporaires ont été supprimés. Play arrêté, aucun package ni niveau modifié restant à sauvegarder.

## Limites

- Acteurs créés par script : la pose à la souris (menu B, aperçu, grille, clic) n'a pas été jouée. La démolition a été testée par appel de `RefundBuilding`, pas par la touche X.
- Pas d'essai avec tapis, ni d'ouverture de l'interface avec E : « Gravier » est vérifié dans `ItemLabels`, pas vu à l'écran. Le panneau du générateur de fortune n'a pas été regardé non plus.
- Le débit de 1 item/s et les 10 mana par craft viennent de la recette et des défauts de classe ; ils n'ont pas été chronométrés ni mesurés précisément.
- `ManaDemandPerSecond` reste à la valeur héritée, comme les autres machines : il n'a pas été réglé sur les « 10 mana/s » comme débit de recharge réseau.
- Le menu B affiche `ItemName`, donc « Washer » (comme « ManualFurnace » aujourd'hui) : `ItemBase` n'a pas de nom affiché. Seule l'interface machine a le libellé « Gravier ».
- `Gravel` est visuellement identique à `Stone` (même mesh, même icône).
- Pas testé en build empaqueté.

## Reste à faire

- Essai manuel : B, poser la laveuse, la brancher, déposer de la pierre avec E ou par tapis, démolir avec X.
- Valider ou remplacer la recette provisoire.
- Mesh de la laveuse, mesh et icône du gravier, nom français dans le menu B.
- Copies d'avant modification des cinq assets modifiés dans `Saved/Temp/ADR128_backup/` (supprimables).
