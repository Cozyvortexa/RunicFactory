# ADR-049 — Suppression de la hotbar d'items : le bâton est toujours en main, la molette change de rune

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : runes (`ADR/runes/`)
- **Tâches roadmap** : M02, M07, C08
- **Complète** : ADR-040, ADR-047

## Contexte

Le GDD remplace l'ancienne hotbar d'items par la **barre de runes** : un emplacement par slot de rune du bâton ; la touche de l'emplacement ou la molette change de rune ; le bâton doit être en main pour lancer un sort ; la construction ne demande pas le bâton (menu B, ADR-047). Contrôles : Molette = changer de rune, Maj gauche = courir, B = menu de construction.

Dans `BP_FirstPersonCharacter`, il restait l'ancien système (constat de M07) :
- au BeginPlay : `Create Widget (WBP_Inv_Hotbar)` → `Set HotBarWidget` → `Add to Viewport` → `DisplayHotbar` ;
- molette (`IA_MouseScroll`) : `Cast To BP_Staff` sur `ObjectInHand` ; si Maj gauche enfoncée → `CycleRune` (ADR-040), sinon / cast raté → `SwitchFocusItem(±1)` → `DisplayHotbar`. `SwitchFocusItem` était aussi le seul moyen de prendre le bâton en main (branche « Tool » : Load Class → SpawnActor → Set ObjectInHand → Attach `HandGrip_R`) ;
- getters orphelins : 4 × `Get HotBar_storage`, 1 × `Get FocusItemIndex`.

## Décision

1. **Bâton toujours en main** : au BeginPlay (`Sequence.then_0`, sortie libérée par la suppression du widget), `SpawnActor BP_Staff` (Owner = self, transform identité) → `Set ObjectInHand` → `Attach Actor To Component` (Parent `FirstPersonMesh`, socket `HandGrip_R`, Snap/Snap/KeepRelative, weld), mêmes réglages que la branche « outil » de `SwitchFocusItem`.
2. **Molette = rune, sans modificateur** : `IA_MouseScroll.Started` → `Cast To BP_Staff(ObjectInHand)` → `CycleRune(Select Int(ActionValue > 0 ? 1 : -1))`. Condition Maj gauche (`Is Input Key Down` + `Get Player Controller`) et branche `SwitchFocusItem`/`DisplayHotbar` supprimées. Maj gauche reste libre pour la course (action non créée ici).
3. **Hotbar d'items retirée de l'écran et des entrées** : création de `WBP_Inv_Hotbar`, `Set HotBarWidget`, `Add to Viewport`, les 2 `DisplayHotbar` et leurs entrées supprimés. Plus aucun appel à `SwitchFocusItem`.
4. **Clic gauche pendant la pose** : comme le bâton est désormais toujours valide, un garde a été ajouté : `IA_LeftClick.Triggered` → `Branch(GridPlacer.bIsPlacing)` → *else* seulement → `Cast To BP_Staff` → `Use`. Le chemin `Started` → `bIsPlacing` → `ConfirmPlacement` était déjà en place et n'a pas changé.
5. **Conservé volontairement** : assets `WBP_Inv_Hotbar` ; composant `HotBar_storage` et son `Init` au BeginPlay (encore lu par `BPC_GridPlacer.GiveOrDrop` — en cours de redirection vers `Inventory` par un autre agent —, `BP_GroundCrate` et `WBP_Inv_Hotbar`) ; variables `HotBarWidget` et `FocusItemIndex` ; l'événement `SwitchFocusItem` et son corps, désormais sans appelant (code mort).
6. **Touches 1–9 / AZERTY** : vérifiées dans `IMC_Default` : `One..Nine` et `& é " ' ( - è _ ç` sont mappées uniquement sur `IA_Rune1..9` (`SelectRuneByIndex`). Aucune correction nécessaire.

## Conséquences

- La barre de runes (`WBP_RuneBar`, créée par `BP_Staff`) est visible dès le début puisque le bâton est spawné au BeginPlay ; la hotbar d'items n'apparaît plus.
- On ne peut plus changer d'objet en main : il n'y a plus que le bâton. La construction passe par le menu B (ADR-047).
- Pas de masquage du bâton pendant la pose (bonus non fait) : il reste visible en main pendant le placement.
- **Régression possible** : le chemin `IA_LeftClick.Started` (hors pose) → `Is Valid(ObjectInHand)` → *Is Not Valid* → `GridPlacer.ResumePlacement` n'est plus jamais atteint, car `ObjectInHand` est toujours valide. Si la reprise de pose au clic gauche main vide doit exister, il faut la rebrancher autrement (ex. raccourci dédié ou via le menu B).
- Hors pose, un clic gauche appelle `Use` deux fois potentiellement (`Started` → interface `Use`, `Triggered` → `BP_Staff.Use`) — comportement hérité, inchangé ici, à vérifier par M02.
- Code mort restant : événement `SwitchFocusItem` (Get slotNbr, %, GetItemAt(HotBar_storage), Switch on E_Item_Type, Load Class, SpawnActor, StartPlacement…) et variables `HotBarWidget` / `FocusItemIndex`. Suppression à faire quand `HotBar_storage` ne sera plus lu nulle part.

## Réalisation

`/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter` (EventGraph), compilé (0 erreur, 0 avertissement) et sauvegardé.
- 23 nœuds supprimés : Create Widget (WBP_Inv_Hotbar), Set HotBarWidget, Add to Viewport, 2 × DisplayHotbar, 2 × Self, 2 × Reroute, 2 × Get FocusItemIndex (+1 orphelin), Get HotBarWidget, 2 × Branch, Is Input Key Down, Get Player Controller, 2 × SwitchFocusItem, 4 × Get HotBar_storage orphelins.
- Nœuds ajoutés : Make Transform, Self, `SpawnActor BP Staff`, `Set ObjectInHand`, `Attach Actor To Component` (BeginPlay) ; `Branch` de garde sur `bIsPlacing` (clic gauche Triggered).
- Lien ajouté : `Cast To BP_Staff.then` → `CycleRune` (molette).
- `IA_MouseScroll` : `Started` → `Cast To BP_Staff` → `CycleRune` ; `CastFailed` ne mène plus à rien.
- `IMC_Default`, `BP_Staff`, `WBP_Inv_Hotbar` : non modifiés.
