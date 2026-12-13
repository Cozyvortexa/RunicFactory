# ADR-098 — Coffre : piles pleines, glisser-déposer et focus du menu de sauvegarde

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-13
- **Fonctionnalité** : inventaire (`ADR/inventaire/`)
- **Tâches roadmap** : M06, M09, M25
- **Corrige** : ADR-066, ADR-067, ADR-070

## Contexte
Test en jeu du développeur :
1. Dans le coffre (`BP_BasicStorage`), quand une pile est pleine (`MaxStackSize`), le coffre n'accepte plus l'item au lieu d'ouvrir une case libre avec le reste.
2. Le glisser-déposer ne marche pas sur `WBP_StorageWidget` (joueur → coffre, coffre → joueur, entre cases du coffre).
3. F10 : `LogPlayerController: Error: InputMode:UIOnly - Attempting to focus Non-Focusable widget SObjectWidget`.

Analyse faite par lecture des graphes (éditeur hors PIE, rien lancé en jeu) et de `Inventory.cpp` / `Inventory.h`.

## Cause
**(3) Certaine.** `WBP_SaveMenu` avait `bIsFocusable = false`. Le personnage l'ouvre avec `Set Input Mode UI Only` en lui donnant le focus : Slate refuse un widget utilisateur non focusable.

**(2) et (1) Non reproduites : tout ce qui suit a été vérifié statiquement.**
- `WBP_StorageWidget` : `Storage_TileView` et `Inventory_TileView` ont `EntryWidgetClass = WBP_InventorySlot`, visibilité `Visible`, activées ; la racine est `SelfHitTestInvisible`. L'`OnDrop` du coffre reprend à l'identique le corps validé en ADR-066/067 (boucle sur les entrées affichées des deux TileView, `Is Under Location`, `HandleDrop`). `RefreshInventory` crée bien les `BP_DisplayInventorySlot` avec `SlotIndex` et `OwnerInventory` pour les deux grilles, donc `SlotData` est valide et `MachineRole` reste 0 : le chemin `HandleDrop` rôle 0 s'applique.
- Dans `HandleDrop` (rôle 0), le dépôt entre deux inventaires différents passe par `TransferSlot` → `UInventoryComponent::AddItem`, qui remplit d'abord les piles partielles puis le premier slot vide : le surplus d'une pile pleine déborde donc déjà vers une case libre (joueur → coffre et coffre → joueur). `BP_BasicStorage` (entrée tapis : `TryPullItem` → `AddItem` → `RemoveLastItem` seulement si tout est entré) n'est pas en cause non plus.
- **Trou réel trouvé** : dans le même inventaire (entre cases du coffre ou du joueur), `MoveSlot` renvoie `false` sans rien faire quand la case cible contient un item différent, ou le même item déjà plein. Le glisser « ne marche pas » dans ces cas : pas de fusion partielle, pas d'échange, pas de report du surplus. C'est le seul cas où le coffre « refuse » un item sur la foi du code.
- Aucun défaut C++ de `AddItem` / `TransferSlot` / `AddItemToSlot` n'a été trouvé (registre `PartialSlots` / `EmptySlots` cohérent).

## Décision
1. `WBP_SaveMenu` : classe `Is Focusable = true`. Mode UI et souris visible inchangés (réglés par le personnage).
2. `WBP_InventorySlot.HandleDrop`, rôle 0, même inventaire, sans Maj : si `MoveSlot` échoue, **échanger** les deux cases avec les fonctions C++ existantes, sans nouveau C++ :
   - `RemoveItemAt(cible)` ; si faux, on s'arrête (rien n'a changé) ;
   - `RemoveItemAt(source)` ;
   - `AddItemToSlot(pile source, cible)` puis `AddItemToSlot(pile cible, source)`.
   Les deux cases étant vides après retrait, aucun objet n'est perdu. Le comportement est identique dans l'inventaire joueur et dans le coffre (même widget d'entrée).
3. Fusion jusqu'au max (`MoveSlot`), division Maj (`SplitSlot`, ADR-064), clic droit (`HandleRightClick`) et transferts inter-inventaires (`TransferSlot`, avec débordement vers la première case vide et reste laissé à la source) : inchangés.

## Réalisation
- `/Game/Widgets/Save/WBP_SaveMenu` : `bIsFocusable = true` (CDO), compilé, sauvegardé.
- `/Game/Widgets/WBP_InventorySlot` : dans `HandleDrop`, `MoveSlot.ReturnValue` → Branch ; vrai → Return ; faux → chaîne `RemoveItemAt` (cible) → Branch → `RemoveItemAt` (source) → `AddItemToSlot` → `AddItemToSlot` → Return. Compilé (0 erreur, 0 avertissement), sauvegardé.
- `BP_BasicStorage`, `WBP_StorageWidget`, `WBP_PlayerInventory` : non modifiés (compilés et à jour, 0 erreur). `BP_FirstPersonCharacter`, `BP_Belt`, `BPC_GridPlacer` non touchés. Pas de C++.

## Reste à faire
À tester en jeu (non vérifié) :
- F10 : le log d'erreur `Non-Focusable widget` disparaît, la souris reste visible, les boutons répondent.
- Coffre avec une pile pleine d'un item : glisser un item identique depuis l'inventaire (case pleine ou case vide) → une nouvelle pile s'ouvre dans la première case libre ; coffre plein → le reste revient dans l'inventaire (resté à la source), sans perte.
- Glisser entre cases du coffre : déplacer, fusionner jusqu'au max, échanger deux items différents, Maj = diviser.
- Coffre → inventaire et inventaire → coffre.
- Si le glisser-déposer du coffre échoue encore malgré ce correctif (aucune réaction au dépôt), la cause est ailleurs que dans les graphes lus : vérifier à l'exécution si `WBP_StorageWidget.OnDrop` ou le `OnDrop` de la case est appelé (Print temporaire), et si `SetHudMode` / `Exit widget` du personnage (non modifiable ici) change le mode d'entrée.
- Limite connue : un dépôt joueur → coffre ignore la case visée (`TransferSlot` remplit automatiquement). Un dépôt ciblé exigerait `AddItemToSlot` puis `AddItem` pour le reste (faisable en Blueprint, non fait faute de temps).
- Aucun correctif C++ nécessaire.

## Réalisation 2 (2026-12-13)
Retour du développeur : panneau « Coffre » avec 27 cases mais sans cases du joueur (seul le libellé « Inventaire (I) »), impossible de fermer le coffre, et « après un F9 le stockage redevient buggé ».

### Cause (lecture des graphes, éditeur hors PIE, rien lancé en jeu)
- **Fermeture impossible (certaine)** : `WBP_StorageWidget` n'avait aucun moyen de se fermer. Aucun bouton, aucun `OnKeyDown`, et l'événement `Exit widget` du personnage n'est appelé par personne pour ce widget. De plus `bIsFocusable = false` alors que `SetHudMode(true)` fait `Set Input Mode UI Only` avec ce widget comme focus (même défaut que `WBP_SaveMenu`, ADR-098 Réalisation 1) : aucune touche n'atteint le widget.
- **Grille du joueur vide (probable)** : la grille du joueur n'était remplie que dans `Construct` (cast de `Get Owning Player Pawn` vers `BP_FirstPersonCharacter`, sans chemin d'échec). `OpenStorage` ne rafraîchissait que le coffre. Si le cast échoue ou si l'inventaire du joueur est reconstruit (F9), la grille reste vide. Le joueur passé à `DisplayWidget` (`Player ref`) était valide mais inutilisé pour cela.
- **Hypothèse (a) corrigée par prudence** : `UInventoryComponent::BeginPlay` appelle `Init()` avec `slotNbr` = 1 (défaut du composant) ; le BeginPlay de `BP_BasicStorage` règle `slotNbr = Slot number (27)` mais n'appelait pas `Init()`. Un coffre ne passait à 27 cases que via `ApplySaveData`. `Init()` est idempotent (`SetNum` + `RebuildIndex`), donc l'appel double dans `ApplySaveData` n'était pas destructif.
- **Hypothèse (b) infirmée** : `DisplayWidget` reçoit déjà le joueur par son paramètre `Player ref`, aucune variable posée au placement. **(c)** : `Slot number` = 27 par défaut, identique pour un acteur recréé.

### Décision / correctifs
1. `BP_BasicStorage.BeginPlay` : `Set slotNbr` puis `Init()` (nouveau), puis `Parent: BeginPlay`.
2. `BP_BasicStorage.ApplySaveData` : `Set slotNbr`, puis Branch `Length(GetInventorySlots) != Slot number` ; `Init()` seulement si vrai ; puis `LoadInventoryFromText`.
3. `WBP_StorageWidget` : `bIsFocusable = true` ; bouton « Fermer (E / Echap) » (`CloseButton`) ; événement `CloseStorage` (IsValid(PlayerRef) puis `PlayerRef.Exit widget(self)`) ; override `OnKeyDown` (Échap, E, I appellent `CloseStorage` et renvoient Handled, sinon Unhandled) ; dans `OpenStorage`, après le rafraîchissement du coffre : si `IsValid(PlayerRef)`, `RefreshInventory(PlayerRef.Inventory)`.
4. Compilés (0 erreur) et sauvegardés : `BP_BasicStorage`, `WBP_StorageWidget`. `BP_FirstPersonCharacter` non touché. Pas de C++.

### Reste à faire / limites
- Non testé en jeu. Test : poser un coffre, y mettre des objets, F5, F9, ouvrir avec E (les deux grilles doivent s'afficher), déplacer des objets, fermer par E, Échap, I ou le bouton (souris et mode de jeu rétablis).
- Le rafraîchissement en direct de la grille du joueur reste porté par `Construct` (abonnement) ; `OpenStorage` ne fait que l'affichage initial.
- Le bouton `CloseButton` est placé en (20, 20) sur le canevas : à repositionner si besoin.
- Si le panneau ne reçoit toujours pas les touches, vérifier à l'exécution que le focus clavier est bien sur le widget.
- Aucun correctif C++ nécessaire.

## Réalisation 3 (2026-12-13)
Retour du développeur après test en jeu : bouton « Fermer » à (20, 20) de l'écran recouvrant « Regrouper » ; Échap quitte la simulation ; la touche E ne ferme pas le coffre ; aucune case sous « Inventaire (I) ».

### Causes (lecture des graphes et de la hiérarchie, éditeur hors PIE, rien lancé en jeu)
- **Cases du joueur absentes (très probable)** : `Background` faisait 840 x 380. `Storage_TileView` (27 cases de 88 px, taille Auto) et les deux titres occupaient toute la hauteur ; `Inventory_TileView` (taille Fill) recevait une hauteur nulle. Les cases étaient créées (`RefreshInventory` fonctionne) mais invisibles, avant comme après sauvegarde. Aucun défaut de logique trouvé : `Construct` et `OpenStorage` remplissent bien la grille du joueur.
- **Chevauchement** : `StackAllButton` et `CloseButton` étaient ancrés en haut à gauche du canevas racine, tous deux en (20, 20), donc à l'écran et l'un sur l'autre.
- **Échap** : en PIE, Échap termine toujours la simulation et ne peut pas être intercepté.
- **E ne fonctionne pas (cause identifiée dans l'ordre des nœuds)** : dans `OpenStorage`, `SetHudMode` (`Set Input Mode UI Only` avec ce widget comme focus) était appelé AVANT `Add to Viewport`. Le widget n'étant pas encore dans le viewport, Slate ne pouvait pas lui donner le focus clavier : `OnKeyDown` ne recevait aucune touche. La comparaison de touche (`Equal (Key)` avec E) était correcte.

### Correctifs (`/Game/Widgets/WBP_StorageWidget`)
1. Mise en page : `Background` 840 x 720 (inchangé en largeur, centré, cases 88 px conservées ; 27 cases du coffre sur 3 rangées de 9 + 27 du joueur). Marges verticales ajoutées sous « Coffre » (bas 28) et autour de « Inventaire (I) » pour dégager la ligne des boutons.
2. Boutons sur le panneau (ancre centre de l'écran, alignement (0,0), donc relatifs au panneau) : `StackAllButton` « Regrouper » en (244, -350), 160 x 40, aligné à droite sur la ligne du titre « Coffre » ; `CloseButton` en (64, -350), 170 x 40, à gauche de « Regrouper » (10 px d'écart). Libellé « Fermer (E / I) », police 18 pour les deux boutons.
3. `OnKeyDown` : branche Échap supprimée (nœud `Equal (Key)` Escape et un `OR` retirés) ; reste E OR I → `CloseStorage` → Handled, sinon Unhandled.
4. Nouveau override `OnPreviewKeyDown` : même logique (E OR I → `CloseStorage` → Handled, sinon Unhandled), pour capter la touche avant les enfants focusables (cases, boutons).
5. `OpenStorage` : ordre corrigé en `RefreshInventory` coffre → `RefreshInventory` joueur (`PlayerRef.Inventory`) → `Add to Viewport` → `SetHudMode(true, self)` → `Set Keyboard Focus` (nouveau). La branche « PlayerRef invalide » passe aussi par `Add to Viewport`.
6. Cases du joueur : réutilisation de `Inventory_TileView` (`WBP_InventorySlot`, `BP_DisplayInventorySlot` avec `SlotIndex` et `OwnerInventory`, MachineRole 0, glisser-déposer inchangé, `HandleDrop` ADR-066/067/098). Mise à jour : abonnement `OnInventoryChanged` du joueur dans `Construct` (inchangé) et du coffre dans `OpenStorage`.
7. `WBP_StorageWidget` compilé (0 erreur, 0 avertissement) et sauvegardé. Non modifiés : `WBP_InventorySlot`, `WBP_PlayerInventory`, `BP_BasicStorage`, `BP_FirstPersonCharacter` (`SetHudMode` / `Exit widget` lus seulement). Pas de C++.

### Reste à vérifier en jeu (non testé)
- Ouvrir le coffre avec E : les deux grilles (27 + 27 cases) sont visibles en entier à 1920 x 1080 ; vérifier à une résolution plus basse (hauteur 720 px du panneau : sous 1080 p, réduire à ~76 px ou la hauteur).
- « Regrouper » en haut à droite du panneau, « Fermer (E / I) » à sa gauche, sans chevauchement avec les cases de la première rangée.
- Fermer avec I, avec E (et avec le bouton) : le jeu reprend, la souris est masquée, mode Game Only (`Exit widget`). Échap n'est plus géré (il quitte la simulation en PIE, normal).
- Glisser-déposer coffre <-> inventaire et mise à jour en direct des deux grilles ; F5 / F9 puis réouverture.
- Si E ne ferme toujours pas : le personnage consomme peut-être E (action d'interaction) avant le widget ; vérifier alors le mode d'entrée (`Set Input Mode UI Only`) côté `BP_FirstPersonCharacter` (non modifiable ici).
- Si les cases du joueur manquent encore malgré la hauteur : vérifier que `Construct` a bien lié le joueur (cast de `Get Owning Player Pawn`).

## Réalisation 4 (2026-12-13)
Retour du développeur (test en jeu) : (1) un glisser inventaire → coffre place l'objet dans la première case libre au lieu de la case visée ; (2) la grille du joueur dans le panneau du coffre a des marges irrégulières (cases décalées à gauche, coupée en bas, barre de défilement blanche).

### Causes (lecture des graphes, éditeur hors PIE, rien lancé en jeu)
- **(1)** `WBP_InventorySlot.HandleDrop`, rôle 0, inventaires différents : appel de `TransferSlot` (remplissage automatique via `AddItem`), qui ignore la case visée (limite déjà notée en Réalisation 1).
- **(2)** `Inventory_TileView` était en taille `Fill` dans le `VerticalBox` `Content` : la hauteur restante ne couvrait pas 3 rangées de 88 px, la grille était coupée et une barre de défilement apparaissait en prenant de la largeur (d'où le décalage à gauche). `Storage_TileView` est en `Auto` : propre.

### Correctifs
1. `/Game/Widgets/WBP_InventorySlot`, `HandleDrop`, branche rôle 0 / inventaires différents (la branche `Equal(SourceInventory, OwnerInventory)` vraie, c'est-à-dire déplacement/Maj dans le même inventaire, est inchangée ; le nœud `TransferSlot` n'est plus relié) :
   - `RemoveItemAt(source, SourceIndex, 999999)` → pile A (faux : retour, rien n'a changé) ;
   - `AddItemToSlot(A, OwnerInventory, SlotIndex)` (case visée) ;
   - si A.number = 0 : terminé (case vide : placée ; même item : fusionnée) ;
   - sinon, si quelque chose est entré (fusion partielle jusqu'à `MaxStackSize`) : le reste de A est remis dans la case d'origine (`AddItemToSlot(A, source, SourceIndex)`, vide donc sans perte) ;
   - sinon (rien n'est entré) : `RemoveItemAt(cible, SlotIndex)` → pile B ; échec : A revient à la source ; B de même nom que A (pile pleine du même item) : B est remise en place et A revient à la source ; B d'un autre item : **échange** (`AddItemToSlot(A, cible, SlotIndex)` puis `AddItemToSlot(B, source, SourceIndex)`, les deux cases étant vides, aucun objet perdu).
   - Même logique dans les deux sens (joueur → coffre, coffre → joueur). Non modifiés : rôles 1 et 2 (`TakeInputToSlot` / `TakeOutputToSlot`, ADR-067), `DepositFromInventory`, `SplitSlot` (Maj, même inventaire), `MoveSlot` + échange (même inventaire, Réalisation 1), clic droit. Pas de C++.
2. `/Game/Widgets/WBP_StorageWidget` : nouveau `SizeBox` `Inventory_Size` (largeur 808 = largeur utile du panneau, la même que `Storage_TileView`, hauteur 264 = 3 x 88) sous `Content`, contenant `Inventory_TileView` (9 colonnes x 3 rangées, cases 88 px, mêmes marges que la grille du coffre, plus de barre de défilement). `Background` reste 840 x 720 (contenu : ~ 16 + titres + 264 + 264 + 16, tient sans coupure). `OnDrop` du widget et les variables inchangés.
3. Compilés (0 erreur, 0 avertissement) et sauvegardés : `WBP_InventorySlot`, `WBP_StorageWidget`. Non modifiés : `BP_BasicStorage`, `WBP_PlayerInventory`, `BP_FirstPersonCharacter`, la DataTable des recettes.

### Reste à vérifier en jeu (non testé)
- Joueur → coffre : sur case vide (placé là), même item (fusion jusqu'au max, reste dans l'inventaire), pile pleine (rien ne bouge), autre item (échange), et chaque cas dans le sens coffre → joueur.
- Les cases d'origine retrouvent bien leur contenu (reste, échange) et les deux grilles se mettent à jour en direct.
- Machines (entrée/sortie), Maj (division) et clic droit dans le coffre, déplacement dans le même inventaire : sans régression.
- Marges : grille du joueur alignée avec celle du coffre, 3 rangées complètes, sans barre de défilement ni décalage (1920 x 1080 puis résolution plus basse). L'aperçu hors jeu (`preview_widget`) ne montre pas les entrées dynamiques.
- Si la grille du joueur contient plus de 27 cases (ex. hotbar), elles seraient cachées (hauteur de 3 rangées) : vérifier que `Inventory` du joueur compte bien 27 cases.
- Limite : Maj + glisser entre deux inventaires différents ne divise pas (comme avant : déplacement de la pile entière vers la case visée).
- Le nœud `TransferSlot` n'est plus relié mais reste dans le graphe (à supprimer à la main).
