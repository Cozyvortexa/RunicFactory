# ADR-144 — Bouton temporaire « Me débloquer » dans le menu pause

- **Statut** : implémenté, vérifié en Play (cas nominal)
- **Date** : 2026-12-17
- **Fonctionnalité** : interface (`ADR/interface/`)
- **Tâches roadmap** : demande directe
- **Complète** : ADR-111, 112, 114, 119, 120

## Contexte
Le joueur peut se retrouver coincé. Il faut un bouton temporaire qui le ramène devant le vieux mage, lequel va bientôt être déplacé dans une zone non constructible.

## Décision
Bouton en bas à gauche de l'écran dans `WBP_PauseMenu`. Au clic, `BP_OldMage` est cherché à l'exécution (`GetActorOfClass`), sans position en dur. Destination : 200 uu devant lui (son yaw), regard vers lui ; si `TeleportTo` refuse, essai à +90° puis -90°. Ensuite : vitesse annulée, rotation de contrôle alignée, `ClosePauseMenu` du personnage. Mage absent : message « Vieux mage introuvable ». Trois refus : « Pas de place devant le vieux mage ».

## Réalisation
- `/Game/Widgets/Pause/WBP_PauseMenu` seul : widgets `Button_Unstuck`, `Text_Unstuck` + événement `OnClicked`. Compilé sans erreur, sauvegardé.
- **Vérifié en Play** (`Lvl_FirstPerson`) : joueur placé à (3020, 2160, 698), menu pause ouvert, clic réel sur le widget. Résultat : joueur en (-853, -729, 98), soit 200 uu devant le mage (-700, -600, yaw -140), yaw 40 (face à lui), vitesse 0, menu fermé, jeu dépausé, curseur masqué. Bouton vu en bas à gauche sur capture.

## Limites
- Non testés : mage absent, les deux positions de repli, les trois positions refusées, le mage une fois déplacé.
- Seul l'encombrement est testé par `TeleportTo` ; aucune recherche de sol ni de chemin.
- Si le mage n'est pas chargé (World Partition), il peut ne pas être trouvé.

## Reste à faire
- Retester après le déplacement du mage.
- Retirer le bouton quand il ne sera plus utile.
