# ADR-111 — Menu pause sur Échap

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-16
- **Fonctionnalité** : menu pause (`ADR/menu-pause/`)
- **Tâches roadmap** : M27 (nouvelle), M25, A11
- **Complète** : ADR-091 à 098 (sauvegarde)

## Contexte
Demande du développeur : un menu pause ouvert par Échap, six boutons centrés (Reprendre, Sauvegarder et Charger côte à côte, Option, Retour au menu, Quitter), jeu en pause, même menu d'options que le menu principal, sauvegarde et chargement liés aux boutons et retirés du clavier, Échap pour refermer.

## Décision
- Nouveau widget `/Game/Widgets/Pause/WBP_PauseMenu` : fond assombri, colonne centrée, Sauvegarder et Charger dans une même ligne.
- Le jeu est en pause (`SetGamePaused`) tant que le menu est ouvert ; entrée en mode « jeu et interface », curseur affiché.
- Échap : `IA_CancelPlacement` annule d'abord un placement en cours. Sinon il ouvre le menu, ou le ferme s'il est ouvert. `bTriggerWhenPaused` activé sur `IA_CancelPlacement` pour que la touche marche en pause.
- Sauvegarder et Charger utilisent l'emplacement « Manuel », celui des anciennes touches. F5 et F9 sont retirées de `IMC_Default`. Charger ne ferme le menu que si la sauvegarde existe.
- Retour au menu : sauvegarde sur « Manuel », ferme le menu, puis ouvre la carte `MainMenu`. Quitter : `QuitGame`.
- Option : crée `WBP_Options` (le même widget que le menu principal) au-dessus du menu. Son bouton de sortie le referme. Le bouton Option du menu principal n'avait aucun effet : il ouvre maintenant ce widget.

## Réalisation
- `BP_FirstPersonCharacter` : variable `PauseMenuWidget` ; événements `OpenPauseMenu`, `ClosePauseMenu` (ferme aussi `WBP_Options` s'il est ouvert, reprend le jeu), `TogglePauseMenu`, `QuickSaveGame`, `QuickLoadGame`, `ReturnToMainMenu`. Les anciens nœuds `IA_QuickSave` et `IA_QuickLoad` restent dans le graphe sans touche associée.
- `WBP_PauseMenu` : variable `Player`, six événements `OnClicked` qui appellent le personnage.
- `WBP_Options` : bouton de sortie relié à `RemoveFromParent`.

## Limites
- Rien n'a été testé en jeu (pas de PIE possible depuis l'outil).
- `WBP_Options` est vide (cadre et bouton de sortie).
- Aucun message ne confirme la sauvegarde.
- Échap ne referme pas le menu de construction ou l'inventaire ouverts : il ouvre la pause par-dessus.
- F10 (menu des emplacements de sauvegarde) n'est pas touchée.

## Reste à faire
- Test : Échap en jeu, en pause, avec le menu Option ouvert ; Sauvegarder puis Charger ; Retour au menu puis Start ; Quitter.
- Contenu des options (volume, touches, affichage).
- Message de confirmation de sauvegarde.

## Correction (2026-12-16) — touche P
Dans l'éditeur Unreal, Échap arrête la session Play in Editor : le jeu ne reçoit jamais la touche. Une seconde touche a donc été ajoutée : action `IA_Pause` (`bTriggerWhenPaused` activé), mappée sur **P** dans `IMC_Default`, qui appelle `TogglePauseMenu`. Échap reste actif en jeu lancé en Standalone ou packagé. P ne passe pas par l'annulation du placement : il ouvre la pause même pendant un placement.
La touche P avait d'abord été Tab, remplacée par P à la demande du développeur. P était prévue pour la page de statistiques de production (roadmap V12) : l'une des deux devra changer de touche.

## Correction (2026-12-16) — touche F1
La touche de la seconde pause est finalement **F1** (voir ADR-112) : P est réservée à la page de statistiques. Le panneau « Comment jouer » est décrit dans ADR-112.
