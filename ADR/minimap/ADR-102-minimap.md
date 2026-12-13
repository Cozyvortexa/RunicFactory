# ADR-102 — Minimap vue de dessus

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-13
- **Fonctionnalité** : minimap (`ADR/minimap/`)
- **Tâches roadmap** : M24

## Contexte
Le GDD demande une minimap en haut à gauche : aperçu de la carte vu de dessus, sans les gisements (rôle de la rune Scan), sans carte détaillée. M24 était « En cours » avec la minimap manquante. `BP_FirstPersonCharacter` ne doit pas être modifié.

## Décision
Un acteur autonome placé dans le niveau porte la capture et crée le widget, sans toucher au personnage ni au C++.

- Capture orthographique, nord fixe (haut de l'image = +X), centrée sur le joueur ; un repère « ▲ » au centre tourne avec le lacet du joueur.
- Texture 256 × 256, capture à chaque image. La première version capturait toutes les 0,2 s : au test, la carte saccadait quand le joueur se déplaçait.
- Source `Base Color` : couleurs à plat, indépendantes de l'éclairage et de l'exposition.
- Les acteurs `BP_MinableArea` (et dérivés) sont masqués de la seule capture (`HideActorComponents`), une fois au `BeginPlay`.

## Réalisation
- `/Game/Widgets/Minimap/RT_Minimap` : render target RGBA8 256 × 256.
- `/Game/Widgets/Minimap/M_UI_Minimap` : matériau UI (RGB de `RT_Minimap` vers la couleur finale).
- `/Game/Widgets/Minimap/WBP_Minimap` : cadre 208 × 208 ancré en haut à gauche (24, 24), image `MapImage`, texte `PlayerArrow` ; racine `HitTestInvisible`.
- `/Game/Blueprint/Minimap/BP_MinimapCapture` (parent `Actor`) : composant `Capture` (`SceneCaptureComponent2D`, ortho, largeur 3000 uu, 2000 uu au-dessus du joueur). `BeginPlay` : oriente l'acteur vers le bas, masque les gisements, crée le widget (`AddToViewport`, ZOrder -1 pour rester sous les menus), lance un minuteur vers `UpdateMinimap` (suivi du joueur, `CaptureScene`, rotation du repère), limité à une exécution par image (`Time = 0.001`, `bMaxOncePerFrame`).
- `Lvl_FirstPerson` : un acteur `MinimapCapture` ajouté, non chargé spatialement (`bIsSpatiallyLoaded = false`). Packages enregistrés : le niveau et l'acteur externe `__ExternalActors__/FirstPerson/Lvl_FirstPerson/3/KR/7BT1HBHQSRH7XWPE5MOJ1Q`.
- Le Blueprint compile ; aucun « save all » global.

## Sauvegarde
L'acteur dérive directement d'`Actor` et n'implémente aucune interface (ni `ISaveableActor` ni `BPI_GridPlaceable`) : le chargement F9 ne le détruit pas et la grille l'ignore.

## Limites
- Un gisement apparu après le `BeginPlay` ne serait pas masqué.
- Le feuillage, les machines, les tapis et le personnage apparaissent tels que vus d'en haut ; pas d'icônes.
- La largeur de vue (3000 uu) et la taille du cadre sont des valeurs de départ.

## Reste à faire
Test en jeu (non fait, PIE non lancé) :
- la carte s'affiche en haut à gauche avec des couleurs lisibles, suit le joueur, et le repère tourne dans le bon sens ;
- le repère « ▲ » s'affiche avec la police par défaut ;
- les gisements sont absents de la carte mais visibles dans le monde ;
- pas de chevauchement avec les menus (B, F10, inventaire) à plusieurs résolutions ;
- après F5 / F9, la minimap continue de fonctionner ;
- coût en images par seconde acceptable (la scène est rendue une seconde fois à chaque image) ; sinon, revenir à un intervalle de l'ordre de 0,033 s (30 captures par seconde).
