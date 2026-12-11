# ADR-050 — Boutons « Tout prendre » des machines via des widgets autonomes

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : inventaire (`ADR/inventaire/`)
- **Tâches roadmap** : M09
- **Complète** : ADR-048

## Contexte
ADR-048 : la touche E appelle `DisplayWidget` (BPI_BaseFactoryWidget) sur la machine visée. BP_BaseFactory ouvre WBP_BaseFactoryWidget ; BP_IO_Factory ouvre WBP_IO_Factory (enfant). Les fonctions `TakeAllToInventory(PlayerInventory)` (BP_Extractor sur `InternalStorage` ; BP_IO_Factory sur `OutputStorage`) et `TakeInputToInventory(PlayerInventory)` (BP_IO_Factory, `InputStorage`) existaient, mais aucune interface ne les appelait.

Blocage outil : dans WBP_IO_Factory, `InputSlot` et `OutputSlot` remplissent les NamedSlots hérités `Input_NamedSlot` et `Output_NamedSlot` (et non `Body_NamedSlot`). L'outil MCP refuse d'ajouter un widget dans un NamedSlot hérité (`TREE_ERROR`). Python n'expose pas le `WidgetTree` d'un Widget Blueprint (`widget_tree` introuvable). On ne peut donc pas modifier le Designer de WBP_IO_Factory par automatisation.

## Décision
On contourne le Designer hérité avec des **widgets autonomes** (UserWidget) affichés par-dessus. Ils sont créés et câblés uniquement par graphe.

1. **Extracteur** : nouveau `WBP_Extractor` autonome. BP_Extractor surcharge `DisplayWidget` pour l'ouvrir. On ne l'a pas fait enfant de WBP_BaseFactoryWidget, car remplir un NamedSlot hérité est impossible avec l'outil.
2. **IO_Factory** : nouveau panneau `WBP_IOFactoryActions` (petit cadre ancré au centre-droit) avec « Prendre l'entrée » et « Prendre la sortie ». WBP_IO_Factory le crée à l'ouverture et le retire à sa destruction.
3. La fermeture réutilise les fonctions du joueur appelées par l'ExitButton de WBP_BaseFactoryWidget : `SetHudMode(true, Widget)` à l'ouverture, `Exit widget(Widget)` à la fermeture. Elles gèrent le mode d'entrée et le curseur. On n'a pas dupliqué SetInputModeGameOnly ni bShowMouseCursor.

## Conséquences
- Aucune étape manuelle n'est requise pour que la fonctionnalité marche.
- **Extracteur** : WBP_Extractor n'affiche pas l'inventaire du joueur (TileView), contrairement à WBP_BaseFactoryWidget.
- **IO_Factory** : les boutons sont dans un panneau séparé, pas sous chaque slot. Le visuel est à ajuster (position et taille) dans le Designer de `WBP_IOFactoryActions`, qui est un widget autonome et donc modifiable.
- **Rafraîchissement** :
  - Après un clic, seuls InputSlot et OutputSlot de WBP_IO_Factory sont rafraîchis.
  - La TileView d'inventaire du joueur n'est pas rafraîchie explicitement. L'événement parent `DisplayWidget` la remplit, mais on ne sait pas s'il vide la liste avant : non appelé, pour éviter les doublons.
  - Dans WBP_Extractor, `RefreshStorage` n'est appelé qu'au Construct et après le clic, pas en continu. Le compteur ne bouge donc pas pendant que l'extracteur produit.
- **Dépendance circulaire** : WBP_IO_Factory et WBP_IOFactoryActions se référencent mutuellement (`ActionsPanel` / `OwnerWidget`). Les deux compilent sans erreur.

## Réalisation
Tout est compilé (0 erreur, 0 avertissement) et sauvegardé via MCP. Rien n'a été testé en jeu.

**`/Game/Widgets/Factory/WBP_Extractor`** (nouveau, UserWidget)
- Designer :
  - `Panel_Border`, centré
  - à l'intérieur, `Content_VBox` : `Title_Text` (« Extracteur »), `Storage_Text`, `TakeAll_Button` (« Tout prendre »), `Close_Button` (« Fermer »)
- Variables `ExtractorRef` (BP_Extractor) et `PlayerRef` (BP_FirstPersonCharacter), toutes deux Instance Editable et Expose on Spawn.
- Fonction `RefreshStorage` :
  1. Lit `ExtractorRef.InternalStorage` et le décompose (Break InventorySlot, puis Break ItemBase).
  2. Si `isEmpty`, écrit « Vide » dans `Storage_Text`.
  3. Sinon, écrit `ItemName × number` (NameToString, concaténation, StringToText, SetText).
- `Event Construct` → `RefreshStorage`.
- `OnClicked(TakeAll_Button)` → `ExtractorRef.TakeAllToInventory(PlayerRef.Inventory)` → `RefreshStorage`.
- `OnClicked(Close_Button)` → `PlayerRef.Exit widget(self)`.

**`/Game/Blueprint/Factory/BP_Extractor`**
- `Event DisplayWidget(Player ref)` →
  1. `Create Widget WBP_Extractor` (ExtractorRef = self, PlayerRef = Player ref)
  2. `Player ref.SetHudMode(true, widget)`
  3. `Add to Viewport`

**`/Game/Widgets/Factory/WBP_IOFactoryActions`** (nouveau, UserWidget)
- Designer :
  - `Actions_Border`, ancré à droite (1, 0.5), décalé de 40 px
  - à l'intérieur, `Actions_VBox` : `TakeInput_Button` (« Prendre l'entrée »), `TakeOutput_Button` (« Prendre la sortie »)
- Variables exposées (Expose on Spawn) : `FactoryRef` (BP_IO_Factory), `PlayerRef` (BP_FirstPersonCharacter), `OwnerWidget` (WBP_IO_Factory).
- `OnClicked(TakeInput_Button)` → `FactoryRef.TakeInputToInventory(PlayerRef.Inventory)` → `OwnerWidget.Update InputSlot`.
- `OnClicked(TakeOutput_Button)` → `FactoryRef.TakeAllToInventory(PlayerRef.Inventory)` → `OwnerWidget.Update OutputSlot`.

**`/Game/Widgets/Factory/WBP_IO_Factory`** (graphe uniquement)
- Nouvelle variable `ActionsPanel` (WBP_IOFactoryActions).
- Le panneau est créé dans `Event DisplayWidget` → `Parent: DisplayWidget`, et non au Construct. En effet, BP_IO_Factory appelle `SetWidget` (qui fait AddToViewport, donc Construct) **avant** `SetFactoryRef` : au Construct, `IO_FactoryRef` n'est pas encore à jour. `DisplayWidget` est appelé en dernier, quand les deux références sont posées.
- Enchaînement après `Parent: DisplayWidget` :
  1. Si `ActionsPanel` est valide, `RemoveFromParent`.
  2. `Create Widget WBP_IOFactoryActions` (FactoryRef = IO_FactoryRef, PlayerRef, OwnerWidget = self).
  3. `Set ActionsPanel`.
  4. `Add to Viewport` (ZOrder 10).
- `Event Destruct` → si `ActionsPanel` est valide, `RemoveFromParent`.

**Non touchés** : BPC_GridPlacer, BP_FirstPersonCharacter, IMC_Default, WBP_BuildMenu, WBP_BaseFactoryWidget.

**À vérifier en jeu**
- Ouvrir et fermer chaque machine plusieurs fois.
- Vérifier que le panneau d'actions disparaît avec Exit.
- Vérifier que les clics fonctionnent dans le mode d'entrée posé par `SetHudMode`.
- Vérifier que le texte de l'extracteur est correct.

## Constat pour M09
- **Ce que l'outil MCP ne sait pas faire** : modifier le Designer d'un Widget Blueprint enfant. Il ne peut ni ajouter dans un NamedSlot hérité, ni entourer un widget existant d'un panneau. Python ne donne pas accès au `WidgetTree`.
- **Ce qu'il sait faire de façon fiable** :
  - créer un widget autonome et son arbre (`widget_tree`) ;
  - écrire des graphes complets en un seul batch : variables exposées, fonctions, événements OnClicked, CreateWidget avec pins exposées, appels de fonctions d'autres Blueprints.
- **Recommandation** : pour les UI de machines, utiliser une composition de widgets autonomes créés par graphe, plutôt que l'héritage avec NamedSlots. Ou bien prévoir dans WBP_BaseFactoryWidget des emplacements déjà garnis d'une Vertical Box.
- **Point d'attention** : dans BP_IO_Factory, l'ordre d'initialisation est SetWidget (Construct), puis SetFactoryRef, puis DisplayWidget. Tout code de widget qui dépend des références doit être placé dans `DisplayWidget`, pas dans `Construct`.
