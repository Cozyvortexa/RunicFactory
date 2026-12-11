# ADR-048 — Accès au stockage interne des machines (première étape : « Tout prendre » côté machine)

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : inventaire (`ADR/inventaire/`)
- **Tâches roadmap** : M09

## Contexte
Selon le GDD, le joueur doit pouvoir accéder à tout moment au stockage interne d'une machine, comme dans Satisfactory. Ce qui existe dans l'éditeur :
- IA_Interact (E) → `BP_FirstPersonCharacter` appelle `DisplayWidget(PlayerRef)` (fonction de `BPI_BaseFactoryWidget`).
- `BP_BaseFactory::DisplayWidget` crée `WBP_BaseFactoryWidget`, puis appelle `SetWidget(PlayerRef)` (qui fait SetHudMode + Add to Viewport) et `DisplayWidget`. Ce widget affiche **l'inventaire du joueur** (`PlayerRef.Inventory` → GetInventorySlots → `Add items to TileView`, entrées construites par Construct Object) et un bouton Exit. Il n'affiche pas le contenu de la machine.
- `BP_IO_Factory` surcharge l'événement DisplayWidget et utilise `WBP_IO_Factory` (enfant de WBP_BaseFactoryWidget) : choix de recette et `Display InternalSlot(InputSlot, OutputSlot)` / `Update InputSlot` / `Update OutputSlot`. Les slots sont **affichés seulement** : aucun retrait ni dépôt.
- `BP_Extractor` hérite du DisplayWidget de base : donc l'interface ouverte avec E montre l'inventaire du joueur, sans son `InternalStorage`.
- `BP_BasicStorage` **n'hérite pas** de BP_BaseFactory (parent `Actor`) ; c'est le seul à posséder un vrai `UInventoryComponent` (`Inventory`, 27 slots).
- Constat important : `InternalStorage` (extracteur) et `InputStorage`/`OutputStorage` (IO_Factory) sont des **variables struct `InventorySlot`**, pas des `UInventoryComponent`. Un `GetInternalStorages()` basé sur GetComponentsByClass(InventoryComponent) renverrait un tableau **vide** pour toutes les machines de la famille BP_BaseFactory.
- Widgets d'inventaire réutilisables : `WBP_InventorySlot`, `WBP_InventotyDisplay`, `WBP_Player_Inventory_Widget`, `WBP_Inv_Hotbar` ; le TileView de WBP_BaseFactoryWidget sait déjà afficher un `Array<InventorySlot>`.

## Décision
1. Ne pas créer `GetInternalStorages()` par GetComponentsByClass tant que les machines stockent des structs : il serait trompeur. Deux options pour l'uniformisation (à trancher) :
   - **A (recommandée)** : migrer `InternalStorage`, `InputStorage`, `OutputStorage` vers des `UInventoryComponent` (1 slot chacun) ; `GetInternalStorages()` devient alors trivial et les widgets réutilisent `TransferSlot` / `GetInventorySlots`.
   - **B** : fonction virtuelle `GetInternalStorages() -> Array<InventorySlot>` dans BP_BaseFactory, surchargée par chaque machine, plus des fonctions de retrait/dépôt par index.
2. **Retenu (coordinateur, 2e passe)** : on garde les slots struct tels quels (option A écartée pour l'instant : trop invasive pour le craft et les ports). Chaque machine expose des fonctions publiques de récupération :
   - `TakeAllToInventory(PlayerInventory: InventoryComponent)` : stockage de sortie (`InternalStorage` pour l'extracteur, `OutputStorage` pour BP_IO_Factory) ;
   - `TakeInputToInventory(PlayerInventory)` : `InputStorage` de BP_IO_Factory.
   Corps commun : `PlayerInventory.AddItem(<slot>)` (le paramètre `item` est passé par référence, le reste est réécrit dans la variable), puis si `<slot>.number <= 0` → `Set <slot> = Make InventorySlot(number=0, isEmpty=true)`.
3. Les widgets devront appeler `TakeAllToInventory(PlayerRef.Inventory)` (jamais `HotBar_storage`, obsolète).

## Conséquences
- + Logique de récupération côté acteur, indépendante du widget ; réutilisable par un futur bouton, raccourci ou clic de slot.
- − Rien n'est encore visible pour le joueur : aucun bouton n'est câblé, et l'extracteur n'affiche toujours pas son stockage.
- `AddItem` reçoit le getter de la variable membre sur un paramètre par référence : le reste est réécrit dans la variable (comportement standard du compilateur Blueprint), **non vérifié en jeu**. Le slot est explicitement vidé (`isEmpty=true`, `number=0`) quand tout a été transféré ; le sous-struct `item` est alors remis à ses valeurs par défaut du struct (MaxStackSize peut différer du défaut de la variable, `(MaxStackSize=1)`) — à surveiller si le craft lit `item` sur un slot vide.
- − Les fonctions ne déclenchent pas les délégués du widget (`Update InputSlot` / `Update OutputSlot`) : l'appelant (widget) doit rafraîchir lui-même après l'appel.
- − **Démolition (ADR-039)** : la récupération du contenu à la démolition passe par `GetComponentsByClass(InventoryComponent)`. Les machines à slots (extracteur, fonderie/forge/scierie) n'ont **aucun** InventoryComponent : leur contenu n'est donc **PAS** rendu au joueur à la démolition. Correction prévue côté `BPC_GridPlacer` (hors périmètre de cet ADR) : appeler `TakeAllToInventory` / `TakeInputToInventory` sur la machine avant de la détruire.
- − Limite outillage : l'outil MCP refuse d'ajouter un widget dans une `NamedSlot` héritée (`Body_NamedSlot`) depuis `WBP_IO_Factory` (TREE_ERROR). Les boutons doivent être ajoutés à la main dans l'éditeur UMG, ou en enveloppant `InputSlot`/`OutputSlot` dans une Vertical Box.
- Le stockage (BP_BasicStorage) reste hors de la hiérarchie BP_BaseFactory : il faudra soit lui faire implémenter `BPI_BaseFactoryWidget`, soit le reparenter.

## Réalisation
- `/Game/Blueprint/Factory/BP_Extractor` : nouvelle fonction publique `TakeAllToInventory(PlayerInventory)` → `PlayerInventory.AddItem(InternalStorage)`. Compilé (0 erreur), sauvegardé.
- `/Game/Blueprint/Factory/BP_IO_Factory` : nouvelle fonction publique `TakeAllToInventory(PlayerInventory)` → `PlayerInventory.AddItem(OutputStorage)`. Hérité par BP_Furnace, BP_Forge, BP_Sawmill.
- 2e passe :
  - `BP_Extractor.TakeAllToInventory` et `BP_IO_Factory.TakeAllToInventory` : ajout de la remise à vide du slot (Break → `number <= 0` → Branch → Set slot = Make InventorySlot(0, isEmpty=true)).
  - `BP_IO_Factory.TakeInputToInventory(PlayerInventory)` : nouvelle fonction publique, même logique sur `InputStorage`.
  - Les deux Blueprints compilent (0 erreur, 0 avertissement) et sont sauvegardés.
- Non fait :
  - **WBP_IO_Factory** : boutons « Tout prendre » (entrée / sortie). Tentative d'ajout d'une Horizontal Box dans `Body_NamedSlot` refusée par l'outil (TREE_ERROR). Câblage prévu : `OnClicked` → `IO_FactoryRef.TakeAllToInventory(PlayerRef.Inventory)` → `Update OutputSlot` (resp. `TakeInputToInventory` → `Update InputSlot`), les événements de rafraîchissement existants.
  - **WBP_Extractor** (enfant de WBP_BaseFactoryWidget : `Output_NamedSlot` = `WBP_InventorySlot` alimenté par `Manual Fill(InternalStorage)`, bouton « Tout prendre », Exit et SetHudMode hérités) et surcharge de `DisplayWidget` dans BP_Extractor pour l'ouvrir : non fait (temps).
  - **BP_BasicStorage** : non fait. Pas rapide : il n'hérite pas de BP_BaseFactory et n'implémente pas `BPI_BaseFactoryWidget` ; il faut d'abord lui ajouter l'interface (ou le reparenter), puis afficher son `Inventory` via TileView + `TransferSlot`.
  - Dépôt depuis l'inventaire du joueur vers `InputStorage` ; `GetInternalStorages()` (non pertinent tant que les stockages sont des structs).
- Non touché : BPC_GridPlacer, BP_FirstPersonCharacter, IMC_Default, WBP_BuildMenu. Éditeur hors PIE au moment des modifications.
