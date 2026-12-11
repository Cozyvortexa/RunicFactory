# ADR-056 — Affichage des slots d'inventaire : icône opaque, quantité non éditable, rafraîchissement sur OnInventoryChanged

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : inventaire (`ADR/inventaire/`)
- **Tâches roadmap** : M06, M09
- **Corrige** : ADR-050, ADR-054

## Contexte

Retours du développeur après test :
1. L'icône d'item des slots (`WBP_InventorySlot`, 80×80) s'affiche très pâle / transparente.
2. On peut écrire dans la case de quantité des slots.
3. Dans l'interface d'une machine (`WBP_IO_Factory`, enfant de `WBP_BaseFactoryWidget`), l'item retiré de la sortie de la machine n'apparaît pas dans l'inventaire du joueur affiché dans la TileView.

## Cause

1. L'« image » du slot n'est pas un `Image` mais un `Border` nommé `imageSlot` dont la texture est posée par `SetBrushFromTexture`. Sa `BrushColor` dans le designer vaut `(R=0.90,G=0.86,B=1.0,A=0.32)` (et `ContentColorAndOpacity` A=0.45) : la texture est donc teintée à 32 % d'opacité. Un slot vide garde ce fond violet pâle.
2. La quantité est un `EditableTextBox` (`TextBox`) avec `IsReadOnly = false` et `Visibility = Visible`.
3. Deux causes cumulées dans `WBP_BaseFactoryWidget` (`/Game/Widgets/Factory/`) :
   - (b) dans l'événement `Add items to TileView`, `Branch(Equal(number, 0))` était inversé : la branche *True* (quantité 0, slot vide) construisait le `BP_DisplayInventorySlot` avec `Quantity` et `Icone`, la branche *False* (slot plein) ajoutait un objet vide ;
   - (a) la liste n'était remplie qu'une fois dans `DisplayWidget`, sans `ClearListItems` ni abonnement à `OnInventoryChanged` : aucune mise à jour après « Prendre la sortie ».
   Côté `WBP_PlayerInventory` (`/Game/Widgets/`), `RefreshInventory(Inventory)` vidait bien la liste, mais rien dans le widget ne s'abonnait à `OnInventoryChanged`.

## Décision

- Piloter la visibilité de l'icône par la couleur de brosse du `Border` : blanc opaque `(1,1,1,1)` si une texture valide est fournie, transparent `(0,0,0,0)` sinon (slot vide = pas d'icône ni de fond pâle). La quantité 0 affiche un texte vide (logique `SetQuantityText` existante).
- Garder l'`EditableTextBox` (l'outil MCP ne remplace pas un widget par un autre type sans recâbler le graphe) mais le rendre `IsReadOnly = true` et `Visibility = HitTestInvisible` (ni focus, ni saisie, ni capture de la souris).
- Remettre la branche « quantité == 0 » dans le bon sens.
- Rafraîchir la TileView sur l'événement `OnInventoryChanged` (BlueprintAssignable de `UInventoryComponent`), avec vidage préalable (`ClearListItems`). Dans les widgets de machine la liaison se fait dans `DisplayWidget` (les refs ne sont pas définies au Construct, ADR-050) ; dans `WBP_PlayerInventory` au Construct via `GetOwningPlayerPawn`.
- `Bind Event` utilise `AddUnique` : rappeler `DisplayWidget` ne duplique pas la liaison. Pas de déliaison au Destruct pour l'instant (délégué dynamique sur un widget détruit = référence faible, sans effet).

## Réalisation

**`/Game/Widgets/WBP_InventorySlot`**
- `TextBox` (EditableTextBox) : `IsReadOnly = true`, `Visibility = HitTestInvisible`.
- Nouvel événement personnalisé `UpdateIconOpacity(Icon: Texture2D)` : `IsValid(Icon)` → Branch → `imageSlot.SetBrushColor((1,1,1,1))` / sinon `SetBrushColor((0,0,0,0))`.
- Appelé après `Set Brush from Texture` dans les deux chemins de remplissage : `Event On List Item Object Set` (Icon ← `Icone` du `BP_DisplayInventorySlot`) et `Manual Fill` (Icon ← `Break Item Base.Icone`), avant `SetQuantityText`.

**`/Game/Widgets/Factory/WBP_BaseFactoryWidget`**
- `Add items to TileView` : `ClearListItems(Inventory_TileView)` inséré avant le `For Each Loop` ; Branch `number == 0` : *True* → objet vide, *False* → objet avec `Quantity` + `Icone`.
- `DisplayWidget` : `Bind Event to OnInventoryChanged` (cible `PlayerRef.Inventory`, événement `OnPlayerInventoryChanged`) puis `Add items to TileView(GetInventorySlots)` ; `OnPlayerInventoryChanged` → `Add items to TileView(PlayerRef.Inventory.GetInventorySlots)`.
- `WBP_IO_Factory` appelle déjà `Parent: DisplayWidget` : non modifié.

**`/Game/Widgets/WBP_PlayerInventory`**
- `Event Construct` → `GetOwningPlayerPawn` → `Cast To BP_FirstPersonCharacter` → `Bind Event to OnInventoryChanged` (cible `Inventory`, événement `OnPlayerInventoryChanged`) → `RefreshInventory(Inventory)` ; `OnPlayerInventoryChanged` → `RefreshInventory(Inventory)`.

Les trois Blueprints compilent sans erreur ni avertissement et sont sauvegardés. `BP_DisplayInventorySlot` n'a pas été modifié.

Reste à faire / à vérifier en jeu : que `OnInventoryChanged` est bien diffusé par `UInventoryComponent` lors du transfert sortie machine → joueur ; déliaison au Destruct (optionnelle) ; éventuellement remplacer l'`EditableTextBox` par un `TextBlock` à la main dans l'éditeur.
