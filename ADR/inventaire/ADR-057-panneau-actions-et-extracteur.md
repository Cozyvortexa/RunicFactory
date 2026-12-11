# ADR-057 — Repositionnement du panneau d'actions E/S et affichage fiable du stock de l'extracteur

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : inventaire (`ADR/inventaire/`)
- **Tâches roadmap** : M09
- **Corrige** : ADR-050

## Contexte

Le développeur a testé les éléments livrés par l'ADR-050 et a remonté deux problèmes :

1. Le panneau `WBP_IOFactoryActions` (« Prendre l'entrée » / « Prendre la sortie »), ajouté au viewport en ZOrder 10 et ancré au centre-droit (ancre 1/0,5, position -40/0), recouvre la grille d'inventaire du joueur affichée par l'interface de la machine.
2. `WBP_Extractor` affiche « Vide » même quand l'extracteur contient des items.

Agencement relevé dans `WBP_BaseFactoryWidget` (consulté en lecture seule, résolution de conception 1920×1080) :
- fond `Image_0` : x 16→1906, y 20→899 ;
- grille d'inventaire joueur `Inventory_TileView` : x 1488→1886, y 188→807 (à droite, donc pile sous l'ancien ancrage centre-droit) ;
- `Input_NamedSlot` : x 480→636, y 380→533 ; `Output_NamedSlot` : x 888→1044, y 380→533.

La bande sous le fond (y > 899) est libre.

## Cause

1. **Panneau mal placé** : l'ancrage centre-droit de l'ADR-050 tombe dans la zone x ≈ 1700–1880, y ≈ 540, c'est-à-dire au milieu de `Inventory_TileView`.
2. **« Vide » permanent** : l'ordre d'initialisation n'était pas en cause : `BP_Extractor.DisplayWidget` passe bien `ExtractorRef = self` en Expose on Spawn sur Create Widget, avant Add to Viewport et donc avant Construct. Le défaut vient de `RefreshStorage`, qui choisissait sa branche sur `InternalStorage.isEmpty`. Or :
   - `BP_Extractor.BeginPlay` initialise `InternalStorage` avec `isEmpty = True` et `number = 0` ;
   - `BP_BaseFactory.IncrementeItem` (appelé par `ExtractItem`) ne met à jour que `number`. `PushItem` ne fait que le décrémenter ;
   - **personne ne repasse `isEmpty` à False**, donc la branche « Vide » était prise à chaque appel.
   Autre point : le texte n'était rafraîchi qu'au Construct et après « Tout prendre ». Il restait figé pendant que l'extracteur produisait.

## Décision

1. Placer le panneau d'actions en **bas au centre** de l'écran, dans la bande libre sous le fond de la machine : ancre (0,5 ; 1), alignement (0,5 ; 1), position (0 ; -40). Les deux boutons sont **côte à côte** dans une HorizontalBox.
2. Dans `RefreshStorage`, fonder l'état vide sur **`number <= 0`** au lieu de `isEmpty`. C'est la seule donnée tenue à jour par la logique de l'usine. Ajouter un garde `IsValid(ExtractorRef)`.
3. Rafraîchir **en continu** pendant que le widget est ouvert : timer en boucle de 0,25 s sur `RefreshStorage`, démarré au Construct et arrêté au Destruct.
4. Appeler aussi **explicitement** `RefreshStorage` depuis `BP_Extractor.DisplayWidget` après Add to Viewport, pour que le premier affichage soit correct sans dépendre de l'ordre Construct / références.

## Réalisation

**`/Game/Widgets/Factory/WBP_IOFactoryActions`**
- Ajout de `Actions_HBox` (HorizontalBox) dans `Actions_VBox`. `TakeInput_Button` et `TakeOutput_Button` y sont déplacés (noms inchangés, liaisons OnClicked conservées). `TakeInput_Button` a un padding droit de 16 px.
- `Actions_Border` : ancre (0,5 ; 1), alignement (0,5 ; 1), position (0 ; -40), taille automatique.
- Compilé et sauvegardé.

**`/Game/Widgets/Factory/WBP_Extractor`**
- `RefreshStorage` :
  - `Entry → Branch(IsValid(ExtractorRef)) → Branch existant` ;
  - la condition du Branch existant est maintenant `LessEqual_IntInt(InternalStorage.number, 0)` au lieu de `isEmpty` ;
  - la lecture de `ExtractorRef.InternalStorage` (`item.ItemName` et `number`) est inchangée, ce qui donne « <ItemName> × <number> ».
- EventGraph :
  - `Event Construct → RefreshStorage → Set Timer by Function Name("RefreshStorage", 0,25 s, en boucle)` ;
  - nouvel `Event Destruct → Clear Timer by Function Name("RefreshStorage")` ;
  - le bouton Fermer (`Exit widget`) retire le widget, ce qui déclenche Destruct.
- Compilé et sauvegardé (0 erreur, 0 avertissement).

**`/Game/Blueprint/Factory/BP_Extractor`**
- `Event DisplayWidget` : `Create Widget (ExtractorRef = self, PlayerRef) → SetHudMode → Add to Viewport → RefreshStorage (cible : le widget créé)`.
- Compilé et sauvegardé.

**Non modifiés** (hors périmètre, un autre agent travaille dessus) : `WBP_InventorySlot`, `WBP_BaseFactoryWidget`, `WBP_PlayerInventory`, `WBP_IO_Factory`.

**Reste / points ouverts**
- Non testé en PIE. À vérifier en jeu :
  - le panneau d'actions s'affiche sous le cadre de la machine, sans recouvrement, y compris pour d'autres ratios d'écran ;
  - le texte de l'extracteur s'incrémente en direct.
- `BP_BaseFactory.IncrementeItem` et `BP_Extractor.PushItem` ne maintiennent toujours pas `InventorySlot.isEmpty`. Tout autre consommateur qui lit `isEmpty` sur un stock d'usine aura le même défaut. Correctif recommandé dans un ADR ultérieur : mettre `isEmpty = (number <= 0)` dans ces fonctions.
