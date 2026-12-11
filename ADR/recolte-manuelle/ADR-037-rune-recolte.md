# ADR-037 — La récolte au bâton exige la rune active Harvest

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : récolte manuelle (`ADR/recolte-manuelle/`)
- **Tâches roadmap** : M04
- **Complète** : ADR-024, ADR-032

## Contexte

- `BP_Staff.Use` fait un raycast (300 u) puis, si l'acteur visé implémente `BPI_InteractableObject`, lui envoie `Interact` (puis appelle `TransferToMachine`). La récolte de `BP_MinableArea` (ADR-031/032 : TrySpend 2 mana / 0,2 s, HarvestProgress, HarvestDuration 0,5 s) se déclenchait donc quelle que soit la rune active.
- `DT_Runes` contient 7 lignes ; la rune Récolte a pour nom de ligne et `RuneName` **`Harvest`** (ManaCost 10, bContinuous true).
- `BP_Staff.EquippedRunes` vaut par défaut `("Harvest", "EnergyTransfer")`, `ActiveRuneIndex` = 0 : Harvest est déjà équipée (slot 0) et active par défaut. Aucun changement nécessaire.
- ADR-029 : `TransferToMachine` teste la rune avec `GetActiveRune` → `Equal (Name)` (B = `EnergyTransfer`) → `Branch`.
- Deux classes implémentent l'événement `Interact` : `BP_MinableArea` et `BP_FortuneGenerator`. Un filtre global sur `Interact` aurait donc aussi bloqué le Fortune Generator.
- Touche E (`IA_Interact` dans `BP_FirstPersonCharacter`) : raycast `InteractRange` → test d'interface → `DisplayWidget`. Elle n'appelle pas `Interact` et ne déclenche donc pas la récolte.

## Décision

Filtrer dans `BP_Staff.Use` (et pas dans `BP_MinableArea.Interact`) :
- si l'acteur visé est un `BP_MinableArea` (Cast réussi), `Interact` n'est envoyé que si `GetActiveRune == "Harvest"` (même motif que ADR-029) ; sinon rien n'est appelé ;
- si l'acteur n'est pas un `BP_MinableArea` (Cast échoué, ex. `BP_FortuneGenerator`), le comportement est inchangé : `Interact` puis `TransferToMachine`.

Raisons : le bâton connaît déjà sa rune active (pas besoin de remonter du joueur au bâton depuis `BP_MinableArea`, ni de toucher `BP_FirstPersonCharacter`) ; le Fortune Generator n'est pas affecté. La récolte ne passe que par le bâton avec la rune Harvest, conformément au GDD ; E ne récolte pas (constaté, pas modifié).

## Conséquences

- Rune active ≠ Harvest sur un gisement : `Interact` n'est pas appelé, donc aucun `TrySpend`, aucun mana dépensé, `HarvestProgress` n'avance pas.
- Avec une autre rune sur un gisement, `TransferToMachine` n'est plus appelé non plus (il n'aurait rien fait : le Cast `BP_BaseFactory` échoue sur un gisement).
- `BP_Staff` dépend maintenant de la classe `BP_MinableArea` (Cast). Toute nouvelle ressource récoltable devra être un enfant de `BP_MinableArea` ou être ajoutée au filtre.
- Le nom `Harvest` est codé en dur (comme `EnergyTransfer` dans ADR-029) ; un renommage de la ligne DT_Runes casserait le filtre.
- Aucun retour visuel/sonore quand la mauvaise rune est active (à prévoir éventuellement).

## Réalisation

`/Game/Blueprint/Tool/BP_Staff`, EventGraph, `Event Use` :
- Ajout d'un `Cast To BP_MinableArea` (objet = HitActor via le reroute existant) entre `Branch` (Does Object Implement Interface).then et `Interact`.
  - `CastFailed` → `Interact` (inchangé pour les autres interactables).
  - `then` → nouveau `Branch` dont la condition est `Equal (Name)`(RuneName de `GetActiveRune` en tête de `Use`, `Harvest`) ; `then` → `Interact` ; `else` → rien.
- Print String de debug de la rune active : retiré du flux d'exécution (`GetActiveRune.then` relié directement à `Send_Forward_Raycast`). Sans risque, car il n'avait aucun effet de bord ; les nœuds `Print String` et `To String (Name)` restent dans le graphe, déconnectés de l'exécution (nœuds morts, à supprimer à la main).
- Blueprint compilé (0 erreur, 0 warning) et sauvegardé.
- Non modifiés : `DT_Runes`, `BP_MinableArea`, défauts de `BP_Staff` (Harvest déjà équipée), `BP_FirstPersonCharacter`.
- Non testé en jeu (pas de PIE).
