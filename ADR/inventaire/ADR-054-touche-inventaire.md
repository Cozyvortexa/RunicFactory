# ADR-054 — Touche I : ouverture/fermeture de l'inventaire du joueur

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : inventaire (`ADR/inventaire/`)
- **Tâches roadmap** : M06, M24

## Contexte
Le GDD prévoit « Inventaire : I » (inventaire 9×3, piles de 100). Aucune touche n'ouvrait l'inventaire : le développeur ne pouvait pas vérifier les items rendus par la démolition ou la prise d'items.
Le joueur possède le composant C++ `Inventory` (UInventoryComponent, ADR-015). Widgets existants examinés :
- `WBP_Player_Inventory_Widget` : ébauche (Canvas + Image + TileView), graphe vide, aucune logique de remplissage → non autonome.
- `WBP_InventotyDisplay` : fond + bouton Exit, pas de grille.
- `WBP_BaseFactoryWidget` : affiche l'inventaire du joueur dans `Inventory_TileView` (entrée `WBP_InventorySlot`, 80×80), remplie par l'événement « Add items to TileView » (For Each sur `GetInventorySlots` → Construct `BP_DisplayInventorySlot` → Set Quantity / Set Icone → Add Item). Il est lié aux machines (ADR-050) et ne peut pas être réutilisé seul.
Le menu de construction (ADR-047) suit le schéma : `IA_BuildMenu` Started → IsValid(BuildMenuWidget) → CloseBuildMenu / OpenBuildMenu ; Open = Create Widget → Set variable → Add to Viewport → Set Input Mode Game And UI → bShowMouseCursor = true ; Close = Remove from Parent → variable vidée → Game Only → curseur masqué. `SetHudMode` n'est pas utilisé par le menu de construction (seulement par les widgets de machine).

## Décision
1. Créer un widget autonome `WBP_PlayerInventory` (plutôt que compléter l'ébauche `WBP_Player_Inventory_Widget`, laissée intacte) : titre « Inventaire (I) » et une TileView configurée comme celle de `WBP_BaseFactoryWidget` (même widget de slot, même logique de remplissage).
2. Nouvelle action `IA_Inventory` mappée sur **I** dans `IMC_Default` (vérifié : aucune autre action n'utilisait I).
3. Dans `BP_FirstPersonCharacter`, reproduire exactement le schéma OpenBuildMenu/CloseBuildMenu (ADR-047) avec `OpenInventory`/`CloseInventory` (pas `SetHudMode`, pour rester cohérent avec le menu B qui est aussi un menu « joueur »).
4. Conflit avec le menu de construction : si le menu B est ouvert quand on appuie sur I, **il est fermé d'abord** (CloseBuildMenu), puis l'inventaire s'ouvre.
5. Fraîcheur des données : le widget est **recréé à chaque ouverture** et détruit à la fermeture ; de plus `RefreshInventory` appelle `ClearListItems` avant de remplir, ce qui évite les doublons signalés en ADR-050.

## Conséquences
- Le développeur peut contrôler l'inventaire 9×3 à tout moment avec I.
- Pas de mise à jour en direct pendant que l'inventaire est ouvert (instantané à l'ouverture) ; refermer/rouvrir pour rafraîchir.
- Le remplissage écrit toujours Quantity et Icone (slot vide → 0 et icône nulle). Remarque : dans `WBP_BaseFactoryWidget`, la branche `number == 0` semble inversée (les slots vides reçoivent quantité/icône, les slots pleins un objet vide) — à vérifier par l'agent responsable de ce widget ; non modifié ici.
- Cas non traités : B pressé alors que l'inventaire est ouvert (les deux widgets peuvent se superposer ; le menu B ne ferme pas l'inventaire car BP_FirstPersonCharacter→OpenBuildMenu n'a pas été modifié) ; ouverture de I pendant une interface de machine (E) ; Échap ne ferme pas l'inventaire.
- `WBP_Player_Inventory_Widget` reste une ébauche inutilisée (candidate à suppression).

## Réalisation
- **IA_Inventory** : `/Game/Input/Actions/IA_Inventory` (booléen, déclencheur par défaut), mapping `I` ajouté dans `/Game/Input/IMC_Default`.
- **WBP_PlayerInventory** : `/Game/Widgets/WBP_PlayerInventory`
  - Arbre : CanvasPanel → `Background` (Border centrée 760×330, fond sombre) → `Content` (VerticalBox) → `Title` (TextBlock « Inventaire (I) ») + `Inventory_TileView` (TileView, EntryWidgetClass = `WBP_InventorySlot`, 80×80).
  - Événement `RefreshInventory(Inventory : InventoryComponent)` : ClearListItems → For Each `Inventory.GetInventorySlots` → Construct Object `BP_DisplayInventorySlot` (Outer = self) → Set Quantity (`number`) → Set Icone (`item.Icone`) → `Inventory_TileView.AddItem`.
- **BP_FirstPersonCharacter** (EventGraph, zone x≈8400–11400, y≈4150–5300) :
  - Variable `PlayerInventoryWidget` (WBP_PlayerInventory, catégorie UI).
  - `EnhancedInputAction IA_Inventory` (Started) → IsValid(PlayerInventoryWidget) → vrai : `CloseInventory` / faux : `OpenInventory`.
  - `OpenInventory` : IsValid(BuildMenuWidget) ? CloseBuildMenu → Create Widget WBP_PlayerInventory (Owning Player = GetPlayerController 0) → Set PlayerInventoryWidget → RefreshInventory(Inventory) → Add to Viewport → Set Input Mode Game And UI (focus widget) → bShowMouseCursor = true.
  - `CloseInventory` : IsValid ? Remove from Parent → PlayerInventoryWidget = None → Set Input Mode Game Only → bShowMouseCursor = false.
- Compilé sans erreur ni avertissement et sauvegardé (WBP_PlayerInventory, BP_FirstPersonCharacter, IA_Inventory, IMC_Default).
- À tester en PIE : I ouvre/ferme, contenu après démolition/prise d'items, I avec menu B ouvert, taille de la TileView dans la VerticalBox (passer le slot en « Fill » si la grille apparaît tronquée).
