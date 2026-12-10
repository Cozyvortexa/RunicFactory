# ADR-018 — Jauge de mana dans le HUD

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : HUD du mana (`ADR/hud-mana/`)
- **Tâches roadmap** : M24 (partie mana), suite de M03

## Contexte

Le composant `BPC_Mana` (ADR-017) expose `CurrentMana`, `MaxMana` et le dispatcher `OnManaChanged`, mais rien ne l'affiche.
Le HUD actuel ne contient que la hotbar (`WBP_Inv_Hotbar`) et l'inventaire.

## Décision

- Créer le widget `/Game/Widgets/WBP_ManaBar` : une `ProgressBar` bleue ancrée en bas à gauche.
- Il expose une fonction `SetManaPercent(Percent)` qui met à jour la barre.
- Écart par rapport au plan initial : la création du widget et la liaison ne sont pas dans `BP_FirstPersonCharacter`, mais dans `BPC_Mana` (`ReceiveBeginPlay`). Le `BeginPlay` du personnage est déjà relié à une longue chaîne, et y brancher une nouvelle suite aurait remplacé une liaison existante.
- `WBP_ManaBar` expose la variable `ManaPercent`, liée au pourcentage de la `ProgressBar`. Pas de fonction `SetManaPercent` : le composant écrit la variable directement.
- `BPC_Mana.BeginPlay` : `GetPlayerController(0)`, `Create Widget`, stockage dans `ManaWidget`, `AddToViewport`, puis `BindEvent` sur `OnManaChanged`. Le gestionnaire écrit `ManaPercent = CurrentMana / MaxMana`.
- `BP_FirstPersonCharacter` n'est pas modifié par cette tâche.

## Conséquences

- Le joueur voit son mana ; les coûts de runes (M02, M04, M05) pourront s'y refléter.
- Reste à faire : valeur numérique, couleur d'alerte à faible mana.

## Réalisation

- `/Game/Widgets/WBP_ManaBar` : canvas, `ProgressBar` bleue (300×24) ancrée en bas à gauche, variable `ManaPercent` liée.
- `BPC_Mana` et `WBP_ManaBar` compilent sans erreur ; `BP_FirstPersonCharacter` reste `UpToDate`.
- Non testé en Play In Editor : affichage, position de la barre et mise à jour quand le mana change.
