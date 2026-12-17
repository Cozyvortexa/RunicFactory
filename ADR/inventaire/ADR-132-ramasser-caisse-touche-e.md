# ADR-132 — Récupérer le contenu d'une caisse au sol avec la touche E

- **Statut** : implémenté, testé en PIE avec la touche E simulée (mise en place des cas par script)
- **Date** : 2026-12-17
- **Fonctionnalité** : inventaire (`ADR/inventaire/`)
- **Tâches roadmap** : M06, M08
- **Complète** : ADR-039, ADR-049, ADR-125

## Contexte
Bug signalé en jeu : la caisse au sol apparaît quand l'inventaire est plein, mais on ne peut pas en récupérer le contenu.

Causes trouvées :
1. **Aucune entrée n'appelait `BP_GroundCrate.Interact`.**
   - E (`IA_Interact` → `Send_Forward_Raycast`, portée 600) ne traite que les acteurs implémentant `BPI_BaseFactoryWidget` (appel `DisplayWidget`). La caisse implémente `BPI_InteractableObject` : branche « faux », non câblée.
   - Le clic gauche du bâton (`BP_Staff.Use`) n'envoie `Interact` qu'aux `BP_MinableArea`, avec la rune `Harvest` ; pour la caisse, le cast échoue et part sur `TransferToMachine`.
2. **Défaut secondaire** (lu dans le graphe) : `Interact` versait d'abord dans `HotBar_storage`, qui n'est plus affiché depuis ADR-049. Une fois E rebranché, les items seraient allés dans un stockage invisible.

Ce n'est pas la sauvegarde d'ADR-125 qui casse l'interaction : ce changement ne touche ni E ni le bâton. ADR-039 n'avait pas été testé en jeu, et ADR-125 appelait `Interact` directement par script, ce qui contournait l'entrée.

## Décision
- Brancher la caisse sur E, sans modifier le comportement des machines ni du bâton.
- Ne transférer que vers `Inventory` (celui affiché par la touche I).
- S'il reste des items dans la caisse après E, afficher « Inventaire plein » (Print String, solution minimale).

## Réalisation
Blueprint uniquement. Les deux assets sont compilés et sauvegardés.
- `/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter`, EventGraph : sortie `else` du Branch de `IA_Interact` → `Cast To BP_GroundCrate` (acteur touché) → message `Interact` (Player = self).
- `/Game/Blueprint/BP_GroundCrate`, `Event Interact` : la boucle va directement au `TransferSlot` vers `Player.Inventory` (l'ancien nœud vers `HotBar_storage` n'est plus exécuté) ; sortie « il reste des items » → `Print String` « Inventaire plein », 3 s.

## Vérifications
PIE sur `Lvl_FirstPerson`, autosave arrêtée. Caisse créée par le vrai `BPC_GridPlacer.GiveOrDrop` avec inventaire plein (IronPlate x5). Inventaire préparé et caméra orientée vers la caisse par Python ; **la récupération elle-même est déclenchée uniquement par une frappe simulée de la touche E**, jamais par un appel à `Interact`.

| Cas | Résultat |
|---|---|
| Avant correctif, inventaire vide, E (le trace touche bien `CrateMesh` à 224 uu) | rien ne se passe, caisse IronPlate x5 (bug reproduit) |
| (b) Inventaire plein (27 x Stone 100), E | rien de perdu, caisse IronPlate x5 toujours là, « Inventaire plein » présent dans le log |
| (c) Place pour 3 (26 x Stone 100 + IronPlate 97), E | inventaire IronPlate 100, caisse IronPlate x2 |
| (a) Inventaire vide, E | inventaire IronPlate x2, caisse détruite, `HotBar_storage` vide |
| (d) Caisse IronPlate x2 sauvegardée dans un slot temporaire, ramassée, puis `LoadFromSlot`, inventaire vidé, E | caisse restaurée puis récupérée (IronPlate x2), caisse détruite |

Slot temporaire supprimé. `Manuel.sav` (3329 octets) et `Autosave_0.sav` (6086 octets) : même taille et même date de modification qu'au début. Aucun changement de niveau.

## Limites
- Non testé : vrai clavier/souris, démolition réelle à la touche F, boutons « Charger » / « Reprendre », redémarrage du jeu, build packagé.
- « Inventaire plein » a été constaté dans le log, pas regardé à l'écran. `Print String` ne s'affiche pas en build Shipping.
- Le message apparaît aussi après une récupération partielle (il reste des items).
- Il faut viser le cube lui-même, à 6 m maximum ; aucune invite « E » ni surbrillance.

## Reste à faire
- Test manuel : démolir une machine pleine avec l'inventaire plein, libérer une case, viser la caisse, E.
- Remplacer le `Print String` par un vrai message de HUD avant une build Shipping.
