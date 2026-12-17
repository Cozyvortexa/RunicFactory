# ADR-123 — Sauvegarde de la rotation de la caméra

- Statut : Acceptée (vérifiée dans le Play par script, à confirmer manette/souris en main)
- Date : 2026-12-16
- Fonctionnalité : sauvegarde (`ADR/sauvegarde/`)
- Tâches roadmap : M25
- Complète : ADR-096 (données du joueur), ADR-091, ADR-114 (Reprendre)

## Contexte
Après un chargement, la caméra gardait sa direction d'avant le chargement. ADR-096 sauvegarde `Player.Rotation`, qui est la rotation de l'acteur ; en vue première personne, la direction du regard (lacet et tangage) est la `ControlRotation` du `PlayerController`, qui n'était pas sauvegardée.

## Décision
- Réutiliser le mécanisme existant des valeurs globales, en Blueprint : nouvelle clé `Player.ControlRotation`. Aucun C++ modifié, pas de changement de `SaveVersion`.
- Au chargement, la valeur n'est appliquée que si elle se convertit en rotateur (`OutIsValid`) et si le contrôleur est valide. Une ancienne sauvegarde sans la clé ne touche donc pas à la caméra.
- Le menu pause et Reprendre passent tous deux par `LoadFromSlot`, donc par le même `OnLoadFinishedHandler` : rien à modifier dans les widgets.

## Réalisation
`/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter`, EventGraph, ajouts uniquement (aucun nœud supprimé ni déplacé), compilé sans erreur ni avertissement et sauvegardé :
- `OnBeforeSaveHandler` : après le `SetGlobalValue` de `Player.Rotation`, `SetGlobalValue("Player.ControlRotation", ToString(GetControlRotation))`.
- `OnLoadFinishedHandler` : après le bloc `Player.Rotation` (sortie de `Set Actor Rotation` et sortie `False` de son `Branch`), `GetGlobalValue("Player.ControlRotation")` -> `String To Rotator` -> `Branch` (valeur valide ET contrôleur valide) -> `SetControlRotation`.

### Vérifié
Dans un Play In Editor, en appelant le sous-système par Python, autosave arrêtée, slot temporaire `__M25Test` :
1. Caméra mise à tangage -35, lacet 123, `SaveToSlot` : la clé vaut `P=-35.000000 Y=123.000000 R=0.000000`. Caméra déplacée à 20 / -60, `LoadFromSlot` : `ControlRotation` revenue à -35 / 123.
2. Même slot, jeu en pause (`SetGamePaused`), caméra à 15 / 10, `LoadFromSlot` : revenue à -35 / 123.
3. Ancienne sauvegarde réelle : `Manuel.sav` (ne contient pas la clé), chargée en lecture seule avec la caméra à 27 / 77 : chargement réussi, `ControlRotation` inchangée à 27 / 77, et le `PlayerCameraManager` affiche bien 27 / 77.

Slot de test supprimé. `Manuel.sav` (3253 octets) et `Autosave_0.sav` (6086 octets) ont la même taille et la même date de modification qu'avant l'intervention.

## Limites
- Non testé par les boutons eux-mêmes : clic sur Charger dans le menu pause, F9, menu F10. Le test 2 appelle `LoadFromSlot` en pause, il ne clique pas dans le widget.
- Non testé de bout en bout : Reprendre depuis le menu principal (changement de niveau, `PendingLoad`, délai de 0,5 s). Ce chemin charge toujours `Manuel`, qui n'a pas encore la clé et qu'il était interdit de réécrire. Le code de restauration est celui vérifié en 1.
- Non testé après fermeture et relance du jeu, ni en build packagé.
- Les sauvegardes faites avant ce correctif ne restaurent pas la caméra ; il faut sauvegarder à nouveau.

## Reste à faire
- Confirmer en jeu : sauvegarder en regardant dans une direction précise (en haut ou en bas), regarder ailleurs, charger depuis le menu pause ; puis Retour au menu et Reprendre.
