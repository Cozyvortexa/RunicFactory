# ADR-070 — Interface du coffre (BP_BasicStorage ↔ inventaire joueur)

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-11
- **Fonctionnalité** : stockage (`ADR/machines-debits-et-stockage/`)
- **Tâches roadmap** : M06, M11
- **Complète** : ADR-015, ADR-066

## Contexte

Le GDD demande que « le stockage des machines soit accessible comme dans Satisfactory ». `BP_BasicStorage` (coffre 27 slots 9×3, `UInventoryComponent` `Inventory`, ADR-015) n'avait aucune interface : il n'implémentait pas `BPI_BaseFactoryWidget`, donc la touche E (interaction) ne faisait rien dessus.

Existant réutilisé :
- `WBP_PlayerInventory` : `Inventory_TileView` d'entrées `WBP_InventorySlot`, remplie par des `BP_DisplayInventorySlot` (SlotIndex, OwnerInventory, Icone, Quantity) dans l'événement `RefreshInventory(Inventory)`, rafraîchie sur `OnInventoryChanged` ; override `OnDrop` qui cherche la case sous le curseur (`Is Under Location`) et appelle `WBP_InventorySlot.HandleDrop` (ADR-066). `HandleDrop` gère déjà le transfert entre deux inventaires différents (`TransferSlot`), Maj = `SplitSlot`.
- Chemin d'ouverture machine : `BP_FirstPersonCharacter` appelle le message d'interface `DisplayWidget(Player ref = self)` sur l'acteur visé. Côté widgets machine (`WBP_BaseFactoryWidget`) : `SetWidget` → `PlayerRef.SetHudMode(true, self)` → `Add to Viewport` ; la fermeture passe par `PlayerRef.Exit widget(Widget)` (Remove from Parent + rétablissement du mode d'entrée), déclenchée par le personnage (E / Échap / I) ou un bouton.

## Décision

1. Nouveau widget `WBP_StorageWidget` (`/Game/Widgets/`), obtenu par **duplication de `WBP_PlayerInventory`** pour hériter à l'identique de la mise en page, de la logique de remplissage, du binding joueur et de l'`OnDrop`, plutôt que de recopier ces graphes nœud par nœud.
   - Une seule fonction de remplissage `RefreshInventory(Inventory)` sert aux deux grilles : un `Select` choisit `Storage_TileView` si `Inventory == StorageInventory`, sinon `Inventory_TileView`. Pas de duplication de la logique de remplissage.
   - `OnDrop` parcourt d'abord les entrées affichées d'`Inventory_TileView` puis celles de `Storage_TileView` (deuxième For Each branché sur le `Completed` du premier), avec le même corps (`Get Cached Geometry` → `Is Under Location` → cast `WBP_InventorySlot` → `HandleDrop(Operation, bShift)`). Les transferts coffre ↔ joueur passent donc par le `TransferSlot` existant de `HandleDrop` ; `WBP_InventorySlot` n'est pas modifié.
2. `BP_BasicStorage` implémente `BPI_BaseFactoryWidget` (même chemin que les machines, aucune modification du personnage) : `Event DisplayWidget(Player ref)` → `Create Widget WBP_StorageWidget` (Owning Player = Player Controller 0) → `OpenStorage(InStorage = Inventory, InPlayer = Player ref)`.
3. Le mode d'entrée UI / curseur et la fermeture sont délégués au personnage, comme pour les machines : `OpenStorage` appelle `PlayerRef.SetHudMode(true, self)` puis `Add to Viewport` ; la fermeture E / Échap / I passe par `Exit widget` du personnage.
4. Les bindings `OnInventoryChanged` (coffre et joueur) sont retirés dans `Event Destruct` via des nœuds **Unbind Event** ciblés (et non « Unbind all », qui casserait les autres abonnés comme le HUD).

## Réalisation

**`/Game/Widgets/WBP_StorageWidget`** (nouveau, compilé, sauvegardé)
- Arbre : `Content` (VerticalBox) = `StorageTitle` (« Coffre »), `Storage_TileView`, `Title` (« Inventaire (I) »), `Inventory_TileView` (coffre en haut, joueur en bas) ; bouton `StackAllButton` (« Regrouper », hérité, regroupe l'inventaire joueur). `Storage_TileView` : `EntryWidgetClass = WBP_InventorySlot`, `EntryWidth/EntryHeight = 88`.
- Variables : `StorageInventory` (InventoryComponent), `PlayerRef` (BP_FirstPersonCharacter_C).
- `OpenStorage(InStorage, InPlayer)` : Set StorageInventory → Set PlayerRef → Bind Event `OnInventoryChanged` (coffre) → `OnStorageInventoryChanged` → `RefreshInventory(StorageInventory)` → `SetHudMode(true, self)` → `Add to Viewport`.
- `OnStorageInventoryChanged` → `RefreshInventory(StorageInventory)`.
- `Event Construct` (hérité) : cast du pawn propriétaire, bind `OnPlayerInventoryChanged` sur l'inventaire joueur, `RefreshInventory(inventaire joueur)`.
- `Event Destruct` : Unbind `OnStorageInventoryChanged` du coffre, puis Unbind `OnPlayerInventoryChanged` de l'inventaire joueur.
- `OnDrop` : deux boucles (joueur puis coffre), voir Décision.

**`/Game/Blueprint/BP_BasicStorage`** (modifié, compilé, sauvegardé)
- Interfaces : `BPI_GridPlaceable` (existante) + `BPI_BaseFactoryWidget`.
- `Event DisplayWidget` → `Create Widget(WBP_StorageWidget)` → `OpenStorage(Inventory, Player ref)`.

Non modifiés : `WBP_PlayerInventory`, `WBP_InventorySlot`, `WBP_IO_Factory`, `BP_IO_Factory`, `BP_FirstPersonCharacter`.

**Limites / à vérifier en jeu**
- Taille de `Storage_TileView` dans la VerticalBox (slot Auto par défaut) et du `Background` à vérifier : la grille pourrait être tronquée ou à hauteur nulle ; aligner le slot sur celui d'`Inventory_TileView`.
- La fermeture suppose que le personnage gère E / Échap / I pour le widget enregistré par `SetHudMode` (comme pour les machines) ; à confirmer.
- L'Unbind joueur lit la sortie du cast de `Event Construct` (valeur mise en cache) ; un `PlayerRef.Inventory` serait plus robuste.
- Un nouveau widget est créé à chaque ouverture (comme les machines via `InitFactoryWidget` ? à harmoniser si besoin).
- Bouton « Tout déposer » non réalisé (facultatif).
