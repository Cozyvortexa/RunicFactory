# ADR-120 — Retour au menu : « Quitter sans sauvegarder ? »

- Statut : Acceptée (cas d'échec vérifié en Play in Editor)
- Date : 2026-12-16
- Fonctionnalité : menu pause (`ADR/menu-pause/`)
- Tâches roadmap : M27
- Complète : ADR-111, ADR-119

## Contexte
« Retour au menu » sauvegardait puis ouvrait `MainMenu` sans regarder le résultat : en cas d'échec de la sauvegarde, la progression était perdue sans avertissement. Le développeur veut que le premier clic soit bloqué avec « Quitter sans sauvegarder ? », et qu'un second clic quitte sans sauvegarder.

## Décision
- Sauvegarde réussie : comportement inchangé, retour direct au menu principal.
- Sauvegarde échouée au premier clic : on reste dans le menu pause, le message « Quitter sans sauvegarder ? » s'affiche sans limite de temps.
- Second clic sur « Retour au menu » : retour au menu principal sans nouvelle tentative de sauvegarde.
- Un clic sur « Sauvegarder » désarme la confirmation. Fermer puis rouvrir le menu pause aussi (le widget est recréé).

## Réalisation
- `BP_FirstPersonCharacter` : dans `ReturnToMainMenu`, un Branch sur `bLastSaveSucceeded` après `QuickSaveGame`. Nouvel événement `LeaveToMainMenu` (ferme la pause et ouvre `MainMenu`, sans sauvegarder).
- `WBP_PauseMenu` : variable `bQuitArmed`. Le clic sur `Button_MainMenu` appelle `LeaveToMainMenu` si elle est vraie, sinon `ReturnToMainMenu` puis, en cas d'échec, l'arme et affiche le message dans `Text_SaveFeedback`.
- Les deux Blueprints sont compilés (0 erreur) et sauvegardés.

Vérifié en Play in Editor, avec un échec forcé par un nom d'emplacement invalide :
- premier clic : jeu toujours en pause, « Quitter sans sauvegarder ? » affiché ;
- second clic : `MainMenu` chargé ;
- `Manuel.sav` : même taille et même date avant et après ; nom d'emplacement remis à « Manuel ».

## Limites
- Cas de sauvegarde réussie non rejoué en Play (le test aurait écrasé « Manuel ») ; vérifié par le câblage seulement.
- Désarmement par « Sauvegarder » et par réouverture du menu non rejoués en Play.
- Clics simulés ; build empaqueté non testé.

## Reste à faire
- Test en jeu : « Retour au menu » avec une sauvegarde qui réussit.
