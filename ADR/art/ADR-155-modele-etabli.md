# ADR-155 — Modèle 3D de l'établi (table de craft manuelle)

- Statut : Accepté (première version, partiellement vérifié)
- Date : 2026-12-18
- Fonctionnalité : Apparence de l'établi
- Tâches roadmap : Remplacement des placeholders de la table de craft
- Complète : ADR-137 (retire le placeholder « cube du moteur » de la table de craft)

## Contexte

L'ADR-137 a posé `BP_CraftTable` avec un cube du moteur. Un modèle d'établi a été importé dans `/Game/Asset/Station/`. Il est destiné à la table de craft manuelle uniquement, pas à la table des runes (ADR-139).

Constat : `BP_RuneTable` (acteur placé « TableDesRunes ») est une classe enfant de `BP_CraftTable`. La première version de cette modification avait donc fait hériter la table des runes du modèle d'établi (et vidé son cube). Corrigé, voir Réalisation.

## Décision

- Meshes : `/Game/Asset/Station/SM_CraftBench` (matériau `MI_CraftBench`) et `/Game/Asset/Station/SM_CraftBench_Crystals` (`MI_CraftBench_Crystal`). Pas d'autre candidat d'établi.
- Échelle finale : 1,0. Le mesh fait environ 215 x 98 x 189 cm, pivot au centre-bas. L'échelle 0,5 de la première version donnait un établi d'enfant. Plan de travail mesuré en éditeur : vue de côté depuis une caméra à Z = 92 cm, le bord du plan de travail se trouve à la hauteur de l'horizon, soit environ 92 cm (mesure visuelle, précision de l'ordre de quelques cm), à comparer au mannequin de 180 cm dont la taille arrive à la hauteur de la taille. L'étagère du fond monte à 189 cm.
- Décalage Z du composant : -45 (l'acteur est à Z = 45, le sol à Z = 0, pivot du mesh au sol), valable à l'échelle 1.
- L'acteur placé dans le niveau n'a pas été déplacé.

## Réalisation

- `/Game/Blueprint/Craft/BP_CraftTable` : racine `Table` (sans mesh, sans collision, échelle 1) ; `Bench` (enfant, `SM_CraftBench`, position (0, 0, -45), échelle 1, `BlockAllDynamic`) ; `Crystals` (enfant de `Bench`, sans collision). Compilé, sans erreur, sauvegardé.
- `/Game/Blueprint/Craft/BP_RuneTable` : `Table` remise sur le cube du moteur avec `BlockAllDynamic` ; `Bench` et `Crystals` hérités mais vidés (mesh aucun, `NoCollision`, masqués en jeu). La table des runes retrouve son aspect cube (l'échelle 1 x 0,8 x 0,9 est portée par l'instance placée). Compilé, sauvegardé.
- Acteurs placés de `BP_CraftTable` et de ses enfants dans `Lvl_FirstPerson` : `BP_CraftTable` en (-520, -720, 45), yaw 128,7 : établi ; `TableDesRunes` (`BP_RuneTable`) en (-880, -470, 45), yaw -50 : cube comme avant.
- La dalle jaune vue à côté de l'établi est le `BP_MinableArea` (deux instances, échelle 3, en (-199, -870) et (-198, -431)), sans rapport avec l'établi.
- Dégagement : vieux mage en (-700, -600) et table des runes à plus de 100 cm de l'emprise du nouvel établi ; zones minables à environ 60 cm ou plus ; PlayerStart à (-980, -840), loin. Aucun recouvrement estimé par calcul de l'emprise (non mesuré dans le moteur). Le niveau n'a pas été modifié ni sauvegardé. Au passage, la vérification de placement du moteur signale des intersections avec le paysage (`Landscape_Meadow`), sans effet visible : le sol est le `Floor`, à Z = 0.

### Vérifié

- Compilation de `BP_CraftTable` et `BP_RuneTable` sans erreur.
- Captures éditeur à l'échelle 1 : l'établi touche le sol, le plan de travail est à hauteur de taille du mannequin.
- Capture en Play : établi de taille humaine, au sol, dégagé de la dalle jaune.

### Non vérifié

- E simulé et ouverture de la fenêtre de craft : l'entrée clavier simulée (W) n'a pas déplacé le joueur, non testé.
- Collision du joueur contre l'établi et visée de la trace d'interaction : non testées en jeu (preset identique à l'ancien cube).
- Aspect de la table des runes après correction : non capturée (propriétés relues seulement) ; E sur la table des runes non testé.
- Hauteur de 92 cm : estimation visuelle, pas un calcul sur les sommets.

## Limites

- Collision d'une seule primitive, potentiellement grossière pour l'étagère haute et les pieds.
- Orientation (yaw 128,7 de l'instance) non retouchée ; à juger à la main.
- La table des runes garde son cube placeholder.

## Reste à faire

- Tester à la main E, la collision et la visée sur les deux tables.
- Vérifier le sRGB et les matériaux des textures importées si un défaut apparaît.
- Donner un modèle propre à la table des runes.
