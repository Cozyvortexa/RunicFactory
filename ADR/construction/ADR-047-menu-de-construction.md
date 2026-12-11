# ADR-047 — Menu de construction (touche B) et coût pris dans l'inventaire principal

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : construction (`ADR/construction/`)
- **Tâches roadmap** : M07

## Contexte

Le GDD prévoit ceci : « le menu de construction s'ouvre avec une touche dédiée (B). Le joueur pose une construction dès qu'il possède les ressources nécessaires, avec un aperçu fantôme », « menu de construction par catégories ». La construction ne demande pas le bâton. Clic gauche pose, clic droit annule, R tourne.

Avant cet ADR (ADR-009, 027, 036, 042, 044) :
- la pose partait de l'item sélectionné dans la hotbar (`SwitchFocusItem` → `GetItemAt(HotBar_storage)` → `Load Class Asset Blocking` → `Cast To Actor Class` → `GridPlacer.StartPlacement`) ;
- le coût était retiré de `HotBar_storage` (`RemoveItemAt(FocusItemIndex, LastPlacementCost)` après `ConfirmPlacement`).

Le GDD déclare la hotbar d'items obsolète. Le menu de construction la remplace pour construire, et l'inventaire principal `Inventory` (UInventoryComponent 9×3) remplace `HotBar_storage` comme source des coûts.

`DT_Items` (struct native `FItemBase` : ItemName, MaxStackSize, Icone, ItemType, mesh, EquipmentActorClass, BuildingActorClass, BuildingHologramMesh) **n'a pas de colonne catégorie** : le menu affiche donc une seule liste. `ItemType` vaut `Building` pour les bâtiments, mais il ne permet pas de les répartir en catégories.

## Décision

1. **Entrée** : nouvelle Input Action `IA_BuildMenu` (`/Game/Input/Actions/IA_BuildMenu`), placée sur **B** dans `IMC_Default`. Aucune autre action n'utilisait B (vérifié). Aucun trigger n'est posé sur le mapping : le personnage écoute la sortie `Started`.
2. **Ouverture et fermeture** dans `BP_FirstPersonCharacter` :
   - `IA_BuildMenu.Started` : si `IsValid(BuildMenuWidget)`, appelle `CloseBuildMenu`, sinon `OpenBuildMenu`.
   - `OpenBuildMenu` (custom event) : `Create Widget WBP_BuildMenu` (Owning Player = GetPlayerController(0)), puis `Set BuildMenuWidget`, `AddToViewport`, `SetInputMode_GameAndUIEx` (focus sur le widget) et `bShowMouseCursor = true`.
   - `CloseBuildMenu` (custom event) : si le widget est valide, `RemoveFromParent`, puis `BuildMenuWidget = None`, `SetInputMode_GameOnly` et `bShowMouseCursor = false`.
3. **Widgets** (`/Game/Widgets/Build/`) :
   - `WBP_BuildMenu` : cadre centré `Frame` > `Root` (titre « Construction (B) ») > `EntryList` (VerticalBox). Au `Event Construct`, le widget fait `GetDataTableRowNames(DT_Items)` puis, pour chaque ligne (`ForEach` + `Get Data Table Row`) dont `BuildingActorClass` est valide (`IsValidSoftClassReference`) :
     - il crée un `WBP_BuildMenuEntry` (avec `ItemData` = la ligne) et l'ajoute à `EntryList` ;
     - il fixe `NameText` = ItemName, `CountText` = `GetOwnedItemCount(ItemName)` du personnage, et `Icon` = `SetBrushFromTexture(Icone)` ;
     - il appelle `SetIsEnabled(count > 0)`. Une entrée dont le joueur n'a pas l'item est donc grisée et ne peut pas être cliquée.
   - `WBP_BuildMenuEntry` : `EntryButton` > HorizontalBox (`Icon`, `NameText`, `CountText`). Variable `ItemData` (FItemBase, Instance Editable et Expose on Spawn). Sur `EntryButton.OnClicked` :
     - il récupère le pion propriétaire et le caste en `BP_FirstPersonCharacter` ;
     - il fixe `BuildItemName` = ItemName ;
     - il charge la classe (`Conv_SoftClassReferenceToString` → `MakeSoftObjectPath` → `Conv_SoftObjPathToSoftObjRef` → `LoadAsset_Blocking` → `Conv_ObjectToClass(Class=Actor)`) ;
     - il appelle `CloseBuildMenu`, `GridPlacer.CancelPlacement`, puis `GridPlacer.StartPlacement(ActorClass)`. Cette dernière est l'entrée existante qui démarre la pose et l'aperçu fantôme. La hotbar n'intervient pas.
     - Remarque : la chaîne de conversion remplace un nœud `Cast To Actor Class`, que l'outil MCP n'arrive pas à créer (il crée toujours un cast d'objet).
4. **Coût pris dans `Inventory`** :
   - Nouvelle variable de personnage `BuildItemName` (Name, catégorie Build). Elle est fixée par le menu, et aussi par l'ancien chemin hotbar juste avant son `StartPlacement`, pour que ce chemin reste cohérent.
   - Nouvelle fonction pure `GetBuildSlotIndex() → SlotIndex` : parcourt `Inventory.GetInventorySlots()` et renvoie l'index du premier slot non vide dont `item.ItemName == BuildItemName`, ou -1 s'il n'y en a aucun.
   - Nouvelle fonction pure `GetOwnedItemCount(ItemName) → Count` : somme des `number` des slots non vides de cet item dans `Inventory`. Elle passe par la variable temporaire `OwnedCountTemp`.
   - Dans la chaîne de pose existante, la cible et l'index ont été rebranchés. Les trois nœuds `GetItemAt` (calcul d'`AvailableBuildCount`), `RemoveItemAt` (retrait de `LastPlacementCost` après `ConfirmPlacement`) et `GetItemAt` (contrôle « reste-t-il l'item ») utilisent maintenant `Inventory` (au lieu de `HotBar_storage`) et `GetBuildSlotIndex()` (au lieu de `FocusItemIndex`). Comme la fonction pure est réévaluée après le retrait, un slot qui se vide passe la main au slot suivant du même item. S'il n'y a plus de slot, `GetItemAt` échoue, la logique existante appelle `CancelPlacement` puis `ClearLastBuild`, et la pose s'arrête. Si l'item est absent, `AvailableBuildCount` vaut 0, car le `Select Int` existant donne 0 quand `success` est faux.
   - Le chemin hotbar **a été remplacé**, et non dupliqué, pour la source des coûts.
   - Les 3 `AddItem` de départ du `BeginPlay`, qui donnaient les items initiaux, visent maintenant `Inventory` au lieu de `HotBar_storage`. Sans ce changement, le joueur n'aurait possédé aucun bâtiment dans l'inventaire principal et toutes les entrées du menu seraient grisées.
5. **Clic droit** : rien à changer. `IA_RightClick.Started` appelle déjà `GridPlacer.CancelStep` quand `bIsPlacing` est vrai. La touche R (`IA_RotatePlacement`) et le clic gauche (`ConfirmPlacement`) restent inchangés.
6. **Catégories** : `DT_Items` n'a pas de colonne catégorie, donc le menu affiche une liste unique. Pour ajouter des catégories plus tard, il faudra ajouter un champ `BuildCategory` à `FItemBase`, ce qui demande du C++ (hors périmètre ici).

## Conséquences

- La construction ne dépend plus ni de la hotbar ni du bâton : B → choix → aperçu fantôme → clic gauche pose / clic droit annule / R tourne.
- `HotBar_storage` ne reçoit plus les items de départ, donc la hotbar est vide en pratique. Elle reste compilée et fonctionnelle jusqu'à son retrait.
- Si un item est retiré par un autre biais (coffre, recette) pendant une pose, la pose s'arrête à la confirmation suivante.
- Le compteur affiché dans le menu est calculé à l'ouverture, pas en temps réel. Il faut rouvrir le menu (B) pour le mettre à jour.
- Une ligne sans `Icone` donne un `SetBrushFromTexture(None)` : l'icône apparaît comme un carré blanc. À traiter si c'est gênant (un Branch IsValid suffit).
- En mode Game and UI, la touche B doit rester reçue par Enhanced Input pour fermer le menu. Le widget ne consomme pas B, mais ce point doit être **vérifié en jeu**.
- `GridPlacer.RefundBuilding` et `GiveOrDrop` (remboursement à la destruction) n'ont pas été examinés : il reste à vérifier qu'ils rendent les items dans `Inventory`.

## Réalisation

Assets créés :
- `/Game/Input/Actions/IA_BuildMenu`
- `/Game/Widgets/Build/WBP_BuildMenu`
- `/Game/Widgets/Build/WBP_BuildMenuEntry`

Assets modifiés (compilés sans erreur et sauvegardés) :
- `/Game/Input/IMC_Default` : mapping B → IA_BuildMenu.
- `/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter` :
  - variables `BuildItemName`, `BuildMenuWidget` et `OwnedCountTemp` ;
  - fonctions `GetBuildSlotIndex` et `GetOwnedItemCount` ;
  - events `OpenBuildMenu`, `CloseBuildMenu` et `IA_BuildMenu` ;
  - rebranchement de `GetItemAt`/`RemoveItemAt`/`GetItemAt` de la chaîne de pose vers `Inventory` + `GetBuildSlotIndex` ;
  - `Set BuildItemName` inséré avant le `StartPlacement` de `SwitchFocusItem` ;
  - 3 `AddItem` du `BeginPlay` redirigés vers `Inventory`.
- `BPC_GridPlacer` : **non modifié**. Les fonctions `StartPlacement` et `CancelPlacement` sont réutilisées telles quelles.
- Machines (BP_BaseFactory, BP_IO_Factory, BP_Extractor, BP_BasicStorage et leurs widgets) : non touchées.

Restes liés à la hotbar d'items, à retirer par l'agent suivant (dans `BP_FirstPersonCharacter` sauf mention contraire) :
- le composant `HotBar_storage` et son `Init` au `BeginPlay` ;
- la variable `HotBarWidget`, le widget `WBP_Inv_Hotbar` et le nœud `DisplayHotbar` ;
- la variable `FocusItemIndex` ;
- l'event `SwitchFocusItem` et toute sa chaîne : `Get slotNbr`, `% (Integer)`, `GetItemAt(HotBar_storage)`, `Switch on E_Item_Type`, Load Class / Cast / SpawnActor / Attach de l'outil, et `StartPlacement` hotbar précédé du nouveau `Set BuildItemName` ;
- les 2 appels à `SwitchFocusItem` (molette `IA_MouseScroll`) ;
- les getters orphelins `Get HotBar_storage` (ex-coût) et `Get FocusItemIndex` (ex-coût), ainsi que les 3 getters `Get HotBar_storage` débranchés des `AddItem`.
