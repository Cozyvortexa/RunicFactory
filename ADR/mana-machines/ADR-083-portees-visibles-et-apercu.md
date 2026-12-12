# ADR-083 — Portées visibles et mode aperçu : matériaux et câblage Blueprint

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-11
- **Fonctionnalité** : réseau de mana (`ADR/mana-machines/`)
- **Tâches roadmap** : M17
- **Complète** : ADR-082

## Contexte
ADR-082 a ajouté en C++ `AManaPylon::SetRangeVisible`, `SetPreviewMode`, les propriétés `LinkRangeMaterial` / `MachineRangeMaterial`, et `AManaGenerator::SetPreviewMode`. Il restait la partie Blueprint : deux matériaux de disque, leurs défauts sur `BP_ManaPylon`, et le câblage de `BPI_GridPlaceable` (pose par le GridPlacer).

Lecture du GridPlacer (graphes inspectés, pas de supposition) :
- `BPC_GridPlacer.StartPlacement` fait un `SpawnActor` de **la classe réellement posée** (`ActorClass`), coupe sa collision et son tick, applique le matériau fantôme (`ApplyGhostMaterial`, une seule fois, sur les composants existants à ce moment), puis lance `UpdateGhost`.
- `UpdateGhost` appelle `SetPreviewState(bIsPreview = vrai par défaut, bIsValid = résultat de CanPlace)` sur ce fantôme **à chaque mise à jour** (curseur ou rotation).
- À la confirmation, `ConfirmPlacement` appelle `BP_BuildGrid.PlaceNewActor` : **un nouvel acteur** de la classe est créé, puis `OnPlaced(Cell, RotationSteps, Grid)` est appelé sur lui ; le fantôme est détruit. Le fantôme n'est donc jamais l'acteur posé, et l'acteur posé ne reçoit jamais `SetPreviewState`.
- `OnRemoved` n'est pas utilisé ici (le désenregistrement se fait dans `EndPlay` en C++).

## Décision
- Deux matériaux translucides, Unlit, sans collision (un matériau n'en a pas), double face, pour ne pas dépendre de la lumière : violet clair pour la liaison, turquoise pour les machines. Opacité faible pour que le sol reste lisible quand les deux disques se superposent.
- Câblage identique sur `BP_ManaPylon` et `BP_ManaGenerator` : `SetPreviewState(bIsPreview, _)` → `SetPreviewMode(bIsPreview)` ; `OnPlaced` → `SetPreviewMode(faux)`. Rien à `BeginPlay`.
- **Aperçu = même classe, pas un hologramme** : le fantôme est une vraie instance de `BP_ManaPylon`, donc ses disques s'affichent bien pendant la pose (`SetPreviewMode(vrai)` appelle `SetRangeVisible(vrai)`). Aucune solution côté GridPlacer n'est nécessaire.
- Une fois posé, `SetPreviewMode(faux)` appelle `SetRangeVisible(faux)` : disques masqués ; le panneau pourra les réafficher avec `SetRangeVisible(vrai)`.

## Réalisation
- `/Game/Blueprint/Mana/M_ManaRange_Link` : Translucent, Unlit, double face ; Emissive (0,7, 0,45, 1,0) ; Opacity 0,10. Compile, sauvegardé.
- `/Game/Blueprint/Mana/M_ManaRange_Machine` : Translucent, Unlit, double face ; Emissive (0,1, 0,9, 0,85) ; Opacity 0,14. Compile, sauvegardé.
- `BP_ManaPylon` : défauts `LinkRangeMaterial = M_ManaRange_Link`, `MachineRangeMaterial = M_ManaRange_Machine` ; événements d'interface `SetPreviewState` et `OnPlaced` ajoutés dans l'EventGraph et câblés comme ci-dessus. Compilé sans erreur ni avertissement, sauvegardé.
- `BP_ManaGenerator` : mêmes événements et câblage vers `SetPreviewMode`. Compilé, sauvegardé.
- Détail technique : les événements d'interface se créent avec `create_node` `Event` en passant `memberClass` = `BPI_GridPlaceable_C` ; sans cela l'outil crée un nœud « Event None » inutilisable (deux nœuds de ce type, créés par erreur, ont été supprimés avant le câblage).
- `BP_FirstPersonCharacter`, `BP_BaseFactory`, `WBP_ManaPylon` : non touchés.

## Reste à faire
- **Test en jeu** : choisir le pylône dans le menu de construction : deux disques (violet 1500 uu, turquoise 1000 uu de rayon) doivent suivre le curseur ; pas d'arcs ni de raccordement pendant l'aperçu ; après clic, les disques disparaissent et le pylône rejoint le réseau ; le générateur en aperçu ne produit rien.
- **Matériau fantôme** : `ApplyGhostMaterial` ne s'exécute qu'au spawn, avant la création (paresseuse) des disques : ils devraient garder leurs matériaux translucides. À vérifier visuellement (non fait ici, seulement la compilation).
- **Tick du fantôme** : `SetPreviewMode` est rappelé à chaque `UpdateGhost` (réinitialise les listes de liens et redessine les arcs) ; coût négligeable attendu, à surveiller.
- Le fantôme s'enregistre brièvement au réseau à son `BeginPlay` avant le premier `SetPreviewState` (C++ : l'aperçu n'est pas encore connu) puis se désenregistre : à confirmer qu'aucun arc ne clignote à l'apparition.
- Appels de `SetRangeVisible` depuis le case « Afficher la portée » de `WBP_ManaPylon` : autre chantier (ADR-082, Blueprint point 2).
- `SetPreviewState` ne colore pas les disques selon `bIsValid` ; `GetPlacementData` des deux Blueprints n'a pas été relu ici.
