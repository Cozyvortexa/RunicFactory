# ADR-114 — Bouton Reprendre du menu principal

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-16
- **Fonctionnalité** : menu pause (`ADR/menu-pause/`)
- **Tâches roadmap** : M27, M25
- **Complète** : ADR-111

## Contexte
Le développeur veut un bouton Reprendre sur le menu principal, grisé quand il n'existe aucune sauvegarde.

## Décision
- `WBP_MainMenu` : bouton `Button_Resume` placé sous Start. Sans sauvegarde il est grisé et son opacité passe à 35 % pour que ce soit visible. À la construction, `SetIsEnabled(DoesSaveExist("Manuel"))` le grise s'il n'y a pas de sauvegarde.
- Au clic : `SetGlobalValue("PendingLoad", "1")` sur `RunicSaveSubsystem` (sous-système de la GameInstance, il survit au changement de niveau), puis `OpenLevel("Lvl_FirstPerson")`.
- `BP_FirstPersonCharacter` : événement `LoadIfRequested`, appelé au début de `BeginPlay`. Si `PendingLoad` vaut « 1 », il le remet à « 0 », attend 0,5 s (le temps que le niveau et les acteurs démarrent), puis appelle `LoadFromSlot("Manuel")`.
- Reprendre charge l'emplacement « Manuel », celui des boutons Sauvegarder et Retour au menu.

## Limites
- Non testé en jeu. Le délai de 0,5 s est une valeur choisie sans test : si des acteurs ne sont pas prêts, il faudra l'augmenter.
- Le bouton est grisé d'après le fichier « Manuel » seulement ; les autosaves ne comptent pas.
- Pas de message si le chargement échoue.
- Le niveau se charge d'abord vierge, puis la sauvegarde remplace les acteurs : un court instant avec le monde par défaut est possible.

## Reste à faire
- Test : sans sauvegarde le bouton est grisé ; après Retour au menu, Reprendre recharge la partie.
