# ADR-079 — Pylône de mana : Blueprint, matériaux et panneau d'état

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-11
- **Fonctionnalité** : réseau de mana (`ADR/mana-machines/`)
- **Tâches roadmap** : M17, M19
- **Complète** : ADR-078

## Contexte
ADR-078 a posé le cœur du réseau en C++ (`AManaPylon`, `UManaNetworkSubsystem`). Il restait la partie visible et interactive : un pylône posable, des arcs violets, et un panneau d'état ouvert avec E, sur le modèle des interfaces de machines (ADR-070).

## Décision
- Les arcs et le poteau utilisent le **violet émissif** (couleur du mana dans tout le jeu, GDD) ; l'état coupé passe en gris sombre.
- `BP_ManaPylon` hérite de `AManaPylon` et ne contient que le visuel et l'interaction ; la logique reste en C++.
- Le pylône **reprend les interfaces existantes** plutôt qu'un nouveau mécanisme :
  - `BPI_BaseFactoryWidget.DisplayWidget(Player ref)` : appelée par le joueur sur E, comme pour `BP_BasicStorage` ;
  - `BPI_GridPlaceable` : pour la pose par le GridPlacer.
- Le panneau `WBP_ManaPylon` copie le mécanisme d'ouverture de `WBP_StorageWidget` : `SetHudMode(true, self)` puis `AddToViewport`. La fermeture E / Échap reste gérée par le joueur (qui fait `RemoveFromParent` + `SetHudMode(false)`).
- Le panneau se met à jour par **timer de 0,2 s** démarré à l'ouverture (`SetupPylon`), pas au Construct, car la référence au pylône n'existe qu'après la création.

## Réalisation
Assets créés (aucun asset existant modifié, `BP_FirstPersonCharacter` non touché) :
- `/Game/Blueprint/Mana/M_ManaLink` : Unlit, opaque, émissif (2.75, 0.5, 5.0) soit violet (0.55, 0.1, 1.0) × 5.
- `/Game/Blueprint/Mana/M_ManaLink_Tripped` : Unlit, opaque, gris sombre terne (0.06, 0.06, 0.07).
- `/Game/Blueprint/Mana/M_ManaPylon_Post` : DefaultLit, violet très sombre, léger émissif (matériau du poteau).
- `/Game/Blueprint/Mana/BP_ManaPylon` (parent `/Script/RunicFactory.ManaPylon`) :
  - composant `Post` : `/Engine/BasicShapes/Cylinder`, échelle (0.4, 0.4, 3), position Z 150 (poteau de 0 à 300 uu) ;
  - composant `Orb` : `/Engine/BasicShapes/Sphere`, échelle 0.3, position Z 320, matériau `M_ManaLink` ;
  - défauts : `LinkMaterial = M_ManaLink`, `LinkMaterialTripped = M_ManaLink_Tripped`, `LinkAnchorOffset = (0, 0, 320)` ;
  - interfaces : `BPI_BaseFactoryWidget`, `BPI_GridPlaceable` ;
  - `DisplayWidget` : `GetPlayerController(0)` → `CreateWidget(WBP_ManaPylon)` → `SetupPylon(self, Player ref)` ;
  - `OnBreakerChanged(bNewTripped)` : `SetMaterial(Orb, 0, M_ManaLink_Tripped)` si coupé, sinon `M_ManaLink` ;
  - `GetPlacementData` : empreinte 1x1, hauteur 3 m, rotation non, pivot 0, nom « Pylône de mana » ; `OnPlaced`, `OnRemoved` et `SetPreviewState` sont des événements laissés vides.
- `/Game/Widgets/Mana/WBP_ManaPylon` :
  - titre « Pylône de mana » ; ligne d'état (« Réseau en marche » vert / « Réseau coupé : surcharge » rouge) ; « Production : X mana/s » ; « Demande : Y mana/s » ; « Pylônes : n — Machines : m — Générateurs : g » ; boutons « Relancer le réseau » et « Fermer » ;
  - variables `PylonRef` (`AManaPylon`) et `PlayerRef` ;
  - `SetupPylon(Pylon, Player)` : pose les refs, `SetHudMode(true, self)`, `AddToViewport`, `K2_SetTimer("RefreshStats", 0.2, boucle)` ;
  - `RefreshStats` : `IsValid(PylonRef)`, `GetNetworkStats` → `Break ManaNetworkStats` → mise à jour des textes, couleur d'état, `SetIsEnabled(ResetButton, bTripped)` ;
  - `ResetButton.OnClicked` : `IsValid` puis `ResetBreaker` ; `CloseButton.OnClicked` : `IsValid(PlayerRef)` puis `SetHudMode(false, self)` et `RemoveFromParent` ;
  - `Event Destruct` : `K2_ClearTimer("RefreshStats")`.
- Tous les assets sont compilés et sauvegardés (compilation sans erreur ni avertissement).

## Reste à faire
- **Test en jeu** : poser deux pylônes à moins de 1500 uu, vérifier les arcs violets, puis viser le pylône et appuyer sur E ; provoquer une surcharge et vérifier le gris des arcs, la sphère et le bouton « Relancer le réseau ».
- **Entrée `DT_Items`** pour le pylône (menu B, ADR-047) : confiée à un autre chantier ; `BuildingActorClass` doit viser `BP_ManaPylon`.
- **Vérifier la pose par le GridPlacer** : l'empreinte 1x1 et la hauteur sont des valeurs par défaut à ajuster selon la taille de cellule ; `SetPreviewState` ne change pas encore le matériau de l'hologramme.
- **Vérifier la fermeture** : on a supposé que E / Échap ferment le panneau via le joueur comme pour le stockage ; non contrôlé en jeu. Le panneau n'affiche rien pendant les 0,2 s avant la première mise à jour.
- Le panneau utilise du texte en dur (pas de localisation) ; le style des boutons est celui par défaut d'UMG.
