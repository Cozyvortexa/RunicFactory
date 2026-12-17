# ADR-119 — Message de confirmation de sauvegarde dans le menu pause

- Statut : Acceptée (vérifiée en Play in Editor ; rendu visuel à confirmer en jeu)
- Date : 2026-12-16
- Fonctionnalité : menu pause (`ADR/menu-pause/`)
- Tâches roadmap : M27
- Complète : ADR-111, ADR-112

## Contexte
Le bouton Sauvegarder du menu pause enregistre sur l'emplacement « Manuel » sans aucun retour (limite notée dans ADR-111). `RunicSaveSubsystem.SaveToSlot` renvoie un booléen, qui n'était pas lu. L'événement `QuickSaveGame` est aussi appelé par `ReturnToMainMenu`, dont le comportement ne doit pas changer.

## Décision
- Le résultat de `SaveToSlot` est mémorisé dans une variable du personnage, lue par le menu juste après l'appel. Le flux de `ReturnToMainMenu` n'est pas modifié.
- Le message est un TextBlock du menu pause : « Partie sauvegardée » ou « Échec de la sauvegarde », affiché en `HitTestInvisible` (ne capte pas les clics), sinon `Hidden` (sa place reste réservée, les boutons ne bougent pas à l'affichage).
- Il est masqué après 2 s par l'`Event Tick` du widget, qui tourne pendant la pause (aucun Delay ni Timer). Le pas est plafonné à 0,1 s par image, pour qu'un à-coup dû à la sauvegarde ne l'efface pas aussitôt. Sous 10 images/s, l'affichage dure donc plus de 2 s.
- Le menu pause est recréé à chaque ouverture : à la réouverture, le message est masqué.

## Réalisation
- `BP_FirstPersonCharacter` : variable `bLastSaveSucceeded`. Dans `QuickSaveGame`, mise à faux avant le test `IsValid` (sous-système absent = échec), puis affectée avec le `ReturnValue` de `SaveToSlot`.
- `WBP_PauseMenu` : TextBlock `Text_SaveFeedback` en bas de `MenuColumn`, variable `FeedbackTimeLeft`, nœuds après l'appel `QuickSaveGame` du bouton Sauvegarder et sur `Event Tick`.
- Les deux Blueprints sont compilés (0 erreur) et sauvegardés.

Vérifié en Play in Editor (F1 puis clic simulé sur le widget `Button_Save`, avec un nom d'emplacement temporaire) :
- Succès : avec l'emplacement `__TestM27`, le fichier a été écrit et « Partie sauvegardée » est apparu, jeu en pause.
- Disparition : fenêtre restaurée, le message n'était plus affiché à la lecture suivante (environ 4 s plus tard), le jeu étant toujours en pause.
- Réouverture : message affiché (widgets figés, fenêtre minimisée), F1 pour fermer, F1 pour rouvrir : la nouvelle instance du menu n'affiche pas le message.
- Échec : avec un nom d'emplacement invalide sous Windows (`__TestM27<>|?`), « Échec de la sauvegarde » est apparu.
- Après les essais : nom d'emplacement remis à « Manuel », fichier de test supprimé, nœuds temporaires de suppression retirés. `Manuel.sav` et `Autosave_0.sav` ont la même taille et la même date de modification qu'avant.

## Limites
- L'aspect du message (position, taille, lisibilité) n'a pas été regardé à l'écran : la vérification porte sur les textes visibles des widgets en cours de Play.
- « Ne capte pas les clics » repose sur `HitTestInvisible` ; pas d'essai avec une vraie souris.
- La durée de 2 s n'a pas été chronométrée précisément (seulement : affiché après le clic, disparu environ 4 s plus tard).
- L'échec a été provoqué par un nom invalide ; disque plein, fichier verrouillé ou sous-système absent n'ont pas été essayés. Le message reflète le booléen de `SaveToSlot` : le fichier n'est pas relu.
- `Retour au menu` n'a pas été rejoué en Play ; vérifié seulement par lecture du graphe (mêmes appels, seule la mémorisation du résultat est ajoutée). Il n'affiche pas de message et ne traite toujours pas un échec de sauvegarde.
- Build empaqueté non testé.

## Reste à faire
- Contrôle visuel en jeu et clic réel.
- À décider : bloquer ou avertir `Retour au menu` si sa sauvegarde échoue.
