# ADR-040 — Barre de runes à l'écran et sélection des runes avec Maj+molette

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : runes (`ADR/runes/`)
- **Tâches roadmap** : M02
- **Complète** : ADR-024, ADR-028, ADR-031

## Contexte

M02 demande de choisir les runes avec « 1–9, molette » et d'afficher une barre de runes. Les touches 1 à 9 et la rangée AZERTY sont déjà faites (ADR-028, ADR-031) : `IA_Rune1..9` → `BP_FirstPersonCharacter.SelectRuneByIndex` → cast de `ObjectInHand` en `BP_Staff` → `BP_Staff.SelectRune(Index)`, qui écrit `ActiveRuneIndex`.
La molette (`IA_MouseScroll`, événement *Started* dans `BP_FirstPersonCharacter`) change déjà l'objet sélectionné de la hotbar (`SwitchFocusItem`, sens selon `ActionValue > 0`).
Rien n'affichait les runes à l'écran. `BP_Staff.Use` contenait aussi un `Print String` / `To String` de debug qui ne s'exécutait jamais (ADR-037).

## Décision

- **Maj+molette pour les runes**. Si la molette seule parcourait les runes dès que le bâton est en main, le joueur ne pourrait plus quitter le bâton avec la molette. Donc :
  - molette seule : change l'objet de la hotbar, comme avant, dans tous les cas ;
  - Maj gauche + molette, avec `BP_Staff` en main : parcourt les runes équipées en boucle (vers le haut = rune suivante, vers le bas = rune précédente).
  - La touche Maj est lue avec `PlayerController.IsInputKeyDown(LeftShift)`. On n'a pas créé de nouvelle action d'entrée et `IMC_Default` n'a pas changé.
- **`BP_Staff.CycleRune(Direction)`** : nouvel index = `(ActiveRuneIndex + Direction + Len) % Len`, puis appel à `SelectRune`. Ne fait rien si aucune rune n'est équipée.
- **Event dispatcher `OnActiveRuneChanged(NewIndex)`** dans `BP_Staff`. Il est appelé dans `SelectRune`, juste après `Set ActiveRuneIndex`. `SelectRune` est le seul endroit qui écrit la rune active : les touches 1–9 et la molette passent toutes les deux par lui.
- **HUD `WBP_RuneBar`** (`/Game/Widgets/`). Il contient un `TextBlock` `RuneText` ancré en bas au centre, 140 px au-dessus du bord, pour se placer au-dessus de la hotbar. Ce texte affiche les noms des runes équipées, avec la rune active entre crochets, par exemple `  [ Harvest ]      EnergyTransfer    `. Le texte est lié (*binding*) à `GetRuneText`, qui appelle `BP_Staff.GetRuneBarText()`. On affiche les noms et non des icônes, parce que l'icône de `DT_Runes` n'a pas été vérifiée.
- **Création comme `WBP_ManaBar` (ADR-018)**, mais depuis `BP_Staff` : au `BeginPlay`, `Create Widget` (avec `Staff = self`), stockage dans `RuneBarWidget`, puis `Add to Viewport`. À l'`EndPlay`, le widget est retiré avec `Remove from Parent`.

## Conséquences

- Les touches 1–9 et la molette de la hotbar fonctionnent comme avant.
- Visibilité : la barre existe tant que l'acteur `BP_Staff` existe. Si la hotbar détruit l'acteur quand on change d'objet, la barre ne s'affiche que bâton en main. Si l'acteur reste en vie (caché), la barre reste **toujours visible**. Ce point n'a pas été vérifié. Pour la cacher dans ce cas, il faudra régler la visibilité du widget au moment où l'objet en main change, dans le personnage.
- Le texte est recalculé à chaque image par le *binding*. C'est négligeable pour 2 à 9 runes. Le dispatcher `OnActiveRuneChanged` existe déjà, mais `WBP_RuneBar` ne s'y abonne pas encore. On pourra passer à une mise à jour événementielle, avec des icônes, plus tard.
- Maj gauche est codée en dur, donc non configurable dans `IMC_Default`.

## Réalisation

- `BP_Staff` :
  - ajout du dispatcher `OnActiveRuneChanged(int NewIndex)`, appelé dans `SelectRune` ;
  - ajout des fonctions `CycleRune(int Direction)` et `GetRuneBarText() → string` ;
  - ajout des variables `RuneBarText` (string) et `RuneBarWidget` (`WBP_RuneBar`) ;
  - au `BeginPlay` : création du widget et ajout au viewport ; à l'`EndPlay` : retrait du widget ;
  - suppression des nœuds `Print String` et `To String (Name)` de debug dans `Use`. Le `GetActiveRune` de `Use` est conservé, car il sert à `Equal (Name)`.
- `BP_FirstPersonCharacter`, `IA_MouseScroll.Started` :
  - `Cast To BP_Staff(ObjectInHand)` ;
  - si le cast réussit, `Branch(IsInputKeyDown LeftShift)`. Vrai : `CycleRune(SelectInt(1, -1, ActionValue > 0))`. Faux : ancienne branche `SwitchFocusItem` ;
  - si le cast échoue : ancienne branche `SwitchFocusItem`.
- `WBP_RuneBar` (nouveau) : `RootCanvas` > `RuneText`, variable `Staff` (`BP_Staff`, exposée au spawn), fonction pure `GetRuneText` liée au texte.
- Tout compile sans erreur ni avertissement, et tout est sauvegardé. Non testé en PIE.
