# ADR-039 — Caisse au sol pour l'excédent et le contenu des bâtiments démolis

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : inventaire (`ADR/inventaire/`)
- **Tâches roadmap** : M06, M08
- **Complète** : ADR-015, ADR-036

## Contexte
ADR-036 : la démolition (touche F, `BPC_GridPlacer.RemoveTargeted`) appelle `RefundBuilding(Target)`, qui rend l'item DT_Items du bâtiment dans `HotBar_storage` (1, ou une par case pour un belt via `RefundCountTemp`). Deux pertes subsistaient :
1. si l'inventaire est plein, l'excédent renvoyé par `AddItem` (dans `item.number`) était perdu ;
2. le contenu des stockages internes de la machine démolie était détruit avec elle.

Vérifications faites dans l'éditeur :
- `BP_FirstPersonCharacter` possède deux `UInventoryComponent` : `HotBar_storage` et `Inventory` (inventaire principal, ADR-015).
- `BP_BasicStorage` porte un composant `Inventory` (`UInventoryComponent`) ; la taille vient de sa variable `Slot number` (27) copiée dans `Inventory.slotNbr` au BeginPlay. Il n'appelle pas `Init` lui-même et n'implémente aucune interface d'interaction : pas d'UI d'ouverture réutilisable, donc pas d'héritage.
- Les stockages des machines (InputStorage/OutputStorage de BP_IO_Factory, InternalStorage de BP_Extractor) sont traités génériquement : on prend tous les `UInventoryComponent` de l'acteur via `GetComponentsByClass`, sans dépendre de leurs noms (BP_IO_Factory et les autres classes protégées n'ont pas été modifiées).

## Décision
1. **`BP_GroundCrate`** (`/Game/Blueprint/BP_GroundCrate`, Actor, nouveau, pas enfant de BP_BasicStorage) :
   - `CrateMesh` : cube moteur `/Engine/BasicShapes/Cube`, échelle 0.5 (≈ 50 uu), décalé de +25 en Z ; racine.
   - `Inventory` : `UInventoryComponent`, `slotNbr = 27` (même réglage que BP_BasicStorage).
   - Implémente `BPI_InteractableObject`. `Event Interact(Player)` : pour chaque slot, `TransferSlot(i, Player.HotBar_storage, -1)` puis `TransferSlot(i, Player.Inventory, -1)` ; ensuite parcours des slots, si aucun n'a `number > 0` → `DestroyActor`. Sinon la caisse reste avec le reste.
2. **`BPC_GridPlacer.GiveOrDrop(Slot: InventorySlot, Location: Vector)`** :
   - copie `Slot` dans `RefundSlotTemp` (variable membre, nécessaire car `AddItem` modifie l'item par référence) ;
   - `HotBar_storage.AddItem(RefundSlotTemp)` ; si reste > 0 et `Inventory` valide → `Inventory.AddItem(RefundSlotTemp)` ;
   - si reste > 0 : réutilise `DropCrateTemp` s'il est valide, sinon spawn d'un `BP_GroundCrate` à `Location` (AlwaysSpawn) mémorisé dans `DropCrateTemp`, puis `DropCrateTemp.Inventory.AddItem(RefundSlotTemp)`.
3. **`RefundBuilding`** (branche « item trouvé ») :
   `DropCrateTemp = None` (une caisse au plus par démolition) → `GiveOrDrop(item du bâtiment × RefundCountTemp, Target.GetActorLocation)` → pour chaque `UInventoryComponent` de `Target` (`GetComponentsByClass` + cast) → pour chaque slot avec `number > 0` → `GiveOrDrop(slot, position)` → retour `bRefunded = true`.

## Conséquences
- Plus aucune perte à la démolition tant que la caisse (27 slots) suffit ; au-delà, `AddItem` dans la caisse laisse un reste qui est perdu (cas extrême : machine très pleine + joueur plein).
- `bRefunded` vaut désormais true même si tout ou partie est parti dans la caisse ; il reste false si le bâtiment n'a pas de ligne DT_Items (dans ce cas, le contenu des stockages n'est PAS rendu non plus, la boucle étant dans la branche « trouvé »).
- Les stockages ne sont pas vidés (pas de `RemoveItemAt`) : ils disparaissent avec l'acteur juste après. Si `RemoveActor` échouait après un remboursement, il y aurait duplication (déjà vrai pour l'item du bâtiment avec ADR-036).
- **Items en transit sur un belt : non traités** (ce ne sont pas des `UInventoryComponent` ; ils sont perdus à la démolition du belt).
- La caisse n'a pas d'UI : interaction = tout ramasser. Pas de persistance/sauvegarde spécifique.
- Init de l'inventaire de la caisse : on s'appuie, comme BP_BasicStorage, sur l'initialisation du composant au BeginPlay (exécuté pendant le SpawnActor, donc avant l'`AddItem`). À vérifier en jeu.

## Réalisation
- Créé : `/Game/Blueprint/BP_GroundCrate` (composants `CrateMesh`, `Inventory` ; variable `bHasItemsLeft` ; event `Interact`).
- Modifié : `/Game/Blueprint/Grid/BPC_GridPlacer` — variables `RefundSlotTemp` (InventorySlot) et `DropCrateTemp` (BP_GroundCrate), fonction `GiveOrDrop`, graphe `RefundBuilding` recâblé (l'ancien nœud `AddItem` direct et son Return Node sont désormais orphelins, non exécutés, à supprimer lors d'un nettoyage).
- Les deux Blueprints compilent sans erreur ni avertissement et sont sauvegardés. Aucun test en PIE.
