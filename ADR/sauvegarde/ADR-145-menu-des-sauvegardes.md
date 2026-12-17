# ADR-145 — Menu des sauvegardes dans le menu pause

- **Statut** : implémenté (v1), vérifié en Play sur un slot de test
- **Date** : 2026-12-17
- **Fonctionnalité** : sauvegarde (`ADR/sauvegarde/`)
- **Tâches roadmap** : demande directe
- **Complète** : ADR-091, ADR-094

## Contexte
Sauvegarder / Charger du menu pause n'utilisaient que le slot `Manuel`. Il faut une liste de sauvegardes, chacune avec sa date et son heure.

## Décision
- Panneau `SavePanel` dans `WBP_PauseMenu`, ouvert par Sauvegarder ou Charger : Emplacement 1 (= `Manuel`), 2 à 5 (= `Manuel_2..Manuel_5`), et « Sauvegarde auto » (= `Autosave_0`, visible en chargement seulement).
- Chaque ligne : `jj/mm/aaaa  hh:mm` ou « Vide » ; « date inconnue » si le fichier existe mais que `GetSlotInfo` échoue.
- Horodatage : `URunicSaveGame::Timestamp`, déjà écrit par le C++ (`FDateTime::UtcNow()`), lu par `GetSlotInfo`. Converti en heure locale avec l'écart `Now - UtcNow` arrondi à la minute. Aucun changement C++ ni de format ; les sauvegardes existantes ont donc leur vraie date.
- Sauvegarde sur slot occupé : premier clic « Écraser ? », second clic sur la même ligne écrit. Chargement : un clic. « Retour » ferme le panneau.

## Réalisation
- Seul asset modifié : `/Game/Widgets/Pause/WBP_PauseMenu` (widgets, événements `RefreshSlotRows`, `SlotRowClicked`, variables `a*`). `aPrefix` (vide par défaut) préfixe les noms de slots et ne sert qu'aux tests. Compilé sans erreur, sauvegardé.
- Les boutons appellent `SaveToSlot` / `LoadFromSlot` du sous-système. `BP_FirstPersonCharacter` non modifié : F5/F9 et « Retour au menu » gardent `Manuel`. « Reprendre » du menu principal inchangé. Les anciens appels `QuickSaveGame` / `QuickLoadGame` du widget ne sont plus reliés aux deux boutons.
- **Vérifié en Play**, clics réels sur les widgets, autosave arrêtée :
  - liste de chargement avec les vraies sauvegardes : Emplacement 1 `17/12/2026 15:12` (cohérent avec la date du fichier, 14:12 UTC), auto `16/12/2026 12:23` (fichier : 11:23 UTC) ; capture regardée ;
  - avec `aPrefix = ZZTest_` : sauvegarde sur slot vide (fichier créé, « Partie sauvegardée »), ligne auto masquée en mode sauvegarde, 1er clic sur slot occupé = « Écraser ? » sans écriture (mtime inchangé), 2e clic = fichier réécrit ;
  - chargement du slot de test après déplacement du joueur : position sauvegardée restaurée, menu fermé, jeu dépausé ;
  - slot de test supprimé ; `Manuel.sav` et `Autosave_0.sav` inchangés (taille et mtime).

## Limites
- Non testés : slots 3 à 5 en écriture, « date inconnue », échec d'écriture, chargement d'une usine chargée, build packagé, F5/F9 et « Retour au menu » (chemins non modifiés).
- L'heure locale utilise le décalage horaire actuel : une sauvegarde faite avant un changement heure d'été/hiver s'affiche décalée d'une heure.
- Seule `Autosave_0` est listée, alors que l'autosave peut tourner sur `Autosave_1` et `Autosave_2`.
- « Retour au menu » et F5 écrivent toujours dans `Manuel` (Emplacement 1) sans confirmation, même après avoir chargé un autre emplacement.

## Reste à faire
- Décider si « Retour au menu » / F5 doivent viser le dernier emplacement utilisé.
- « Reprendre » du menu principal : charger la sauvegarde la plus récente.
- Lister `Autosave_1` / `Autosave_2`.
