# ADR-148 — Sélection d'une sauvegarde depuis le menu principal

- **Statut** : implémenté, vérifié en partie en Play in Editor (voir Limites)
- **Date** : 2026-12-17
- **Fonctionnalité** : sauvegarde (`ADR/sauvegarde/`)
- **Tâches roadmap** : demande directe
- **Complète** : ADR-145, ADR-146, ADR-147

## Contexte
Le menu principal ne permettait que « Reprendre » (emplacement courant). Pour charger un autre emplacement, il fallait entrer en jeu puis passer par le menu pause.

## Décision
- Bouton « Charger une partie » sous « Reprendre ». Il ouvre un panneau intermédiaire : Emplacement 1 (`Manuel`), 2 à 5 (`Manuel_2..Manuel_5`), « Sauvegarde auto » (`Autosave_0`), et « Retour ».
- Ligne lisible : `jj/mm/aaaa  hh:mm` (heure locale, même calcul qu'ADR-145). Fichier absent : « Vide », désactivée. Fichier présent mais `GetSlotInfo` en échec : « Illisible », désactivée.
- « Charger une partie » est grisé seulement si aucun des six fichiers n'existe.
- Le chargement réutilise le mécanisme de « Reprendre » : valeurs globales `PendingSlot` + `PendingLoad`, puis ouverture de `Lvl_FirstPerson`. `LoadIfRequested` appelle déjà `RememberSlot` après un chargement réussi (ADR-146) : un emplacement manuel devient courant, `Autosave_0` laisse « aucun emplacement courant ».

## Réalisation
- Seul asset modifié : `/Game/MainMenu/WBP_MainMenu` (widgets `Button_OpenLoad`, `LoadPanel` ; événements `RefreshLoadRows`, `LoadPickedSlot` ; variable `aIdx` ; appel de `RefreshLoadRows` au Construct). Compilé sans erreur, sauvegardé. Aucun changement C++, de niveau, ni des autres Blueprints.
- La logique de liste est recréée dans ce widget sur le modèle de `WBP_PauseMenu` (non modifié) ; elle n'est pas partagée.
- **Vérifié en Play in Editor** depuis la map `MainMenu`, clics sur les widgets :
  - ouverture du panneau (capture regardée) : Emplacement 1 `17/12/2026 21:15`, 2 à 5 « Vide » désactivés, Sauvegarde auto `16/12/2026 12:23` ;
  - « Retour » : retour au menu principal (capture regardée) ;
  - clic sur « Sauvegarde auto » : niveau de jeu ouvert, journal `Chargement 'Autosave_0' : 5 acteurs recrees sur 5`, emplacement courant relu vide ;
  - clic sur « Emplacement 1 » : journal `Chargement 'Manuel'`, emplacement courant relu `Manuel` ;
  - « Reprendre » en un clic : journal `Chargement 'Manuel'`.
- Autosave arrêtée après chaque chargement. `Manuel.sav` et `Autosave_0.sav` inchangés (taille, mtime, SHA-256). `RunicCurrentSlot.sav` a été réécrit par le jeu pendant les tests ; en fin de test il est identique octet pour octet à celui du départ (même SHA-256, valeur `Manuel`), seule sa date de modification a changé.

## Limites
- **Non testés** : « Illisible » (aucun fichier corrompu créé volontairement), « Charger une partie » grisé sans aucune sauvegarde, emplacements 2 à 5 occupés, chargement en échec, build packagé, navigation clavier/manette.
- Un chargement en échec suit le chemin existant de « Reprendre » : le niveau est déjà ouvert quand l'échec survient.
- L'état « Illisible » dépend de ce que `GetSlotInfo` renvoie faux sans planter, ce qui suppose le correctif C++ d'ADR-147 compilé.
- Seule `Autosave_0` est listée (comme ADR-145). L'heure affichée utilise le décalage horaire actuel.

## Reste à faire
- Tester « Illisible » une fois ADR-147 compilé et validé.
- Lister `Autosave_1` / `Autosave_2` si souhaité.
