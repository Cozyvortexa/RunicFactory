# ADR-073 — Menu de construction absent du dépôt Git (.gitignore)

- **Statut** : correctif `.gitignore` appliqué ; assets à pousser depuis le PC d'origine
- **Date** : 2026-12-11
- **Fonctionnalité** : construction (`ADR/construction/`)
- **Tâches roadmap** : M07
- **Corrige** : ADR-047, ADR-052

## Contexte
Le développeur a récupéré le projet par Git sur une autre machine. Le personnage y est cassé, et le log de l'éditeur montre plusieurs erreurs :
- `While trying to load package /Game/FirstPerson/Blueprints/BP_FirstPersonCharacter, a dependent package /Game/Widgets/Build/WBP_BuildMenu was not available` ;
- `BP_FirstPersonCharacter` ne compile plus : « Create Widget must have a class specified » et « In use pin Build Menu Widget no longer exists ».

Le dossier `Content/Widgets/Build/` (`WBP_BuildMenu`, `WBP_BuildMenuEntry`, ADR-047 et 052) n'existe pas sur la nouvelle machine.

## Cause
La ligne 80 du `.gitignore` contient `Build`, sans barre oblique. Pour Git, un motif sans `/` s'applique à **tout** dossier de ce nom, à n'importe quelle profondeur. `Content/Widgets/Build/` était donc ignoré : ses `.uasset` n'ont jamais été commités. La règle visait seulement le dossier `Build/` à la racine du projet (sorties de packaging), déjà couvert par les lignes 52 à 61.

Les autres paquets introuvables (`/Game/LevelPrototyping/...`, `/Game/AssetSimple/...`) manquaient déjà sur le premier PC. Ils ne viennent pas de ce problème.

## Décision
- Remplacer `Build` par `/Build/` : seul le dossier `Build` à la racine reste ignoré.
- Ne pas renommer le dossier `Content/Widgets/Build/`. Le renommer casserait les références existantes, et la règle corrigée suffit.
- Pour les prochains assets, éviter les noms de dossier qui correspondent aux règles génériques du `.gitignore` (`Build`, `Binaries`, `Intermediate`, `Saved`, `DerivedDataCache`).

## Réalisation
- `.gitignore` modifié sur la nouvelle machine (ligne 80 : `/Build/`).
- À faire par le développeur :
  1. Sur la nouvelle machine : commiter et pousser le `.gitignore`. Ne pas sauvegarder `BP_FirstPersonCharacter` dans son état cassé : l'éditeur pourrait le réenregistrer sans les nœuds du menu.
  2. Sur le PC d'origine (`C:\dev\RunicFactory`) : `git pull`, puis `git add Content/Widgets/Build` (ou `git add -f Content/Widgets/Build` avant le pull), commit et push.
  3. Sur la nouvelle machine : fermer l'éditeur, `git pull`, rouvrir. `BP_FirstPersonCharacter` doit recompiler sans erreur.
  4. Vérifier avec `git status` sur le PC d'origine qu'aucun autre asset de `Content/` n'est resté non suivi.
