# ADR-112 — Panneau « Comment jouer » et pause sur F1

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-16
- **Fonctionnalité** : menu pause (`ADR/menu-pause/`)
- **Tâches roadmap** : M27
- **Complète** : ADR-111

## Contexte
Dans l'éditeur Unreal, Échap arrête la session de test (ADR-111). Une seconde touche de pause a d'abord été Tab, puis P, mais P est prévue pour la page de statistiques (V12). Le développeur a demandé F1, et un panneau d'aide à droite du menu pause.

## Décision
- `IA_Pause` est mappée sur **F1** dans `IMC_Default` (P et Tab retirées). F1 était libre. `bTriggerWhenPaused` reste actif, donc F1 ferme aussi le menu.
- `WBP_PauseMenu` reçoit un panneau « Comment jouer » ancré à droite, centré en hauteur, sur fond sombre. Il liste les touches et leur action, lues dans `IMC_Default` : déplacement, souris, saut, clic gauche, clic droit, molette, 1 à 9, E, B, R, X, I, Échap, F1, F10, puis (16 décembre) deux lignes d'inventaire : clic droit sur un emplacement (diviser la pile en deux, `HandleRightClick` → `SplitSlot`) et glisser-déposer, avec Maj pour ne déplacer que la moitié (`HandleDrop`, `bShift` → `SplitSlot`, sinon `MoveSlot`/`TransferSlot`).

## Réalisation
- Widgets `HowToPlay` (Border) et enfants dans `WBP_PauseMenu` ; une ligne par touche (nom en jaune, action en blanc).
- Le texte du clic droit (« Pose : annuler l'étape (départ d'un belt) ») a été corrigé le 16 décembre : l'ancien texte « tirer un câble entre deux ports » décrivait le prototype. Le graphe du personnage envoie CancelStep pendant une pose et un raycast sinon.

## Limites
- La liste est écrite à la main : elle ne suit pas `IMC_Default`. Changer une touche impose de modifier le panneau.
- Dispositions AZERTY seulement.
- Non testé en jeu (aperçu hors jeu vérifié).

## Reste à faire
- Test en jeu : ouverture et fermeture par F1.
- Générer la liste depuis les mappages si les touches deviennent reconfigurables.
