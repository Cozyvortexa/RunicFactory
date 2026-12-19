# ADR-173 — Croix de suppression par ligne dans le menu principal

- **Statut** : PARTIEL. Implémenté, compilé (0 erreur, 0 avertissement) et sauvegardé ; AUCUN test en jeu, aucune capture.
- **Date** : 2026-12-18
- **Fonctionnalité** : sauvegarde / menu principal (`ADR/sauvegarde/`)
- **Tâches roadmap** : M27
- **Révise** : ADR-169 pour le menu principal (le « mode suppression » est remplacé). Le menu pause (`WBP_PauseMenu`) n'est pas concerné ici.
- **Complète** : ADR-170 (liste à 8 lignes)

## Contexte
ADR-169 avait câblé un bouton « Supprimer... » + mode suppression (clic sur la ligne). Demande utilisateur : un petit bouton carré « ✕ » à gauche de chaque ligne, avec confirmation. Seul `WBP_MainMenu` est modifié.

## Décision
- Chaque ligne `Button_LoadN` (N=0..7) est placée dans un `HorizontalBox` `Row_N` : `SB_DelN` (SizeBox 48x48, alignement centre vertical) contenant `Button_DelN` et `Text_DelN` « ✕ » (taille 22, justification centre, alignement Center/Center), puis `Button_LoadN` en Fill 1.
- Clic sur ✕ : `aIdx` = N puis événement `AskDelete` : `aDelName` = préfixe + nom de slot (nœud Append existant, même calcul que le chargement), `Text_DelConfirm` = « Supprimer la sauvegarde <nom affiché> ? », puis réaffichage de `Text_DelConfirm`, `Button_DelYes`, `Button_DelNo` (panneau existant réutilisé).
- « Oui » (existant) : `DeleteSlot(aDelName)` -> `DelReset` -> `RefreshLoadRows` -> nouveau lien vers la branche `ResolveResume` (re-grisage de « Reprendre »). « Non » : `DelReset`.
- `RefreshLoadRows` : le bouton de ligne est maintenant lu via `Get Child At(LoadRows,i)` -> cast `HorizontalBox` -> `Get Child At(1)` -> cast `Button`. Après `SetText`, `SB_DelN` (`Get Child At(0)`) reçoit `Set Is Enabled(DoesSaveExist)` : ✕ grisé pour une ligne vide. `DoesSaveExist` est vrai aussi pour une save corrompue : elle reste supprimable.
- `LoadPickedSlot` : sa sortie va directement à `SetGlobalValue(PendingSlot)` (plus de test `aDelMode`) : clic sur la ligne = chargement seul.
- `Button_DelMode` (« Supprimer... ») : Visibility = Collapsed.

## Réalisation
| Élément | Fait | Vérifié |
|---|---|---|
| 8 lignes `Row_N` + croix centrée 48x48 | oui | structure lue après création ; aspect NON vu |
| Boutons de ligne en Fill | oui | valeur lue dans le retour de l'outil |
| `AskDelete` + 8 handlers OnClicked | oui | compilé 0 erreur / 0 avertissement |
| Oui / Non / rafraîchissement | oui | compilé ; NON testé en jeu |
| Re-grisage « Reprendre » après suppression | lien vers `ResolveResume` ajouté | compilé ; NON testé |
| Croix grisée sur ligne vide | oui (`Set Is Enabled`) | NON testé |
| Save corrompue | `DoesSaveExist` | NON testé ; `DeleteSlot` (C++) non relu |
| Clic ligne = Charger seul | oui | NON testé |
| Retrait du bouton « Supprimer... » | Collapsed seulement | widget et événement toujours présents |

## Limites honnêtes
- Rien lancé : pas de PIE, aucune capture ; centrage, tailles et alignement de la croix non vérifiés visuellement.
- Le bouton « Supprimer... » et le code du mode (`aDelMode`, `Button_DelMode` OnClicked, branche orphelin dans `LoadPickedSlot`) ne sont PAS supprimés : masqués/déconnectés, nœuds morts à nettoyer (suppression de nœuds non faite).
- Désactivé et non masqué pour une ligne vide ; la croix ne suit pas une éventuelle visibilité propre de la ligne (aucune dans ce widget lue).
- La relance de la branche `ResolveResume` passe par le nœud « Set bShowMouseCursor » (effet de bord inoffensif attendu, non vérifié).
- Texte de confirmation : nom affiché lu dans une liste fixe (« Emplacement 1..5, Sauvegarde auto 1..3 ») dupliquée dans `AskDelete`.
- Nouveau widget `Row_N` : l'espacement existant des boutons (padding 4, ou 0 pour les lignes 6 et 7) n'est pas harmonisé.

## Reste à faire
Capture et test en Play (préfixe de test) : croix visible/centrée, ligne vide grisée, Oui/Non, save corrompue, « Reprendre »/« Charger une partie » re-grisés ; supprimer `Button_DelMode`, `aDelMode` et nœuds orphelins ; même changement pour `WBP_PauseMenu` si souhaité.

## Nettoyage 19/12
Asset touché : `/Game/MainMenu/WBP_MainMenu` uniquement (aucun save-all, pas de PIE, pas de C++).

### Fait
- Supprimé : widget `Button_DelMode`, variable `aDelMode`, événement `On Clicked (Button_DelMode)` et sa chaîne (Branch, Set aDelMode x2, DelReset appelé, 2 SetText titre), le Branch de `LoadPickedSlot` testant `aDelMode` et sa branche « then » morte (Branch DoesSaveExist, Set aDelName, 3 Set Visibility), plus 7 nœuds purs orphelins (Get x5, DoesSaveExist, GetSaveSubsystem). Total : 22 nœuds.
- `DelReset` : le `Set aDelMode(false)` a été retiré ; `DelReset.then` est reconnecté directement à `Set Visibility(Text_DelConfirm, Collapsed)` puis Yes / No. Logique Oui/Non, `AskDelete`, `DeleteSlot`, `RefreshLoadRows` non modifiés.
- `LoadPickedSlot` -> `SetGlobalValue(PendingSlot)` : lien d'exécution existant conservé.
- `SB_Del0..7` : WidthOverride/HeightOverride = 44 (était 48). `Text_Del0..7` : texte « X », justification centre.

### Vérifié
- Filtre « DelMode » dans l'EventGraph : 0 nœud. `unusedOnly` : 0 nœud après nettoyage.
- Chaîne exec de `DelReset` relue : 3 Set Visibility Collapsed, dans l'ordre.
- Compilation finale : UpToDate, 0 erreur, 0 avertissement, asset sauvegardé.
- Valeurs 44 / « X » / centre lues dans les retours de l'outil.

### NON vérifié
- Aucun test en jeu, aucune capture ni `preview_widget` : rendu, centrage et taille 44x44 non vus.
- Oui / Non, grisage de la croix, re-grisage de « Reprendre » : non testés après nettoyage.
- Police de « X » et taille (22 conservée) non harmonisées avec `WBP_PauseMenu` (non lu, hors périmètre).
- Autres graphes (fonctions) non filtrés sur `aDelMode` ; la suppression de la variable n'a retiré aucun nœud, et la compilation est propre.
- Le statut de l'ADR reste PARTIEL (les « Reste à faire » de test en jeu subsistent).

## Correctif 19/12 : panneau de confirmation jamais affiché

**Cause.** Dans `/Game/MainMenu/WBP_MainMenu` (EventGraph), l'événement custom `AskDelete` enchaînait `Set aDelName` puis `SetText` sur `Text_DelConfirm`, mais la sortie `then` du SetText n'était reliée à rien. Les trois `Set Visibility = Visible` (Text_DelConfirm, Button_DelYes, Button_DelNo) manquaient, probablement coupés lors du nettoyage du 19/12. Le panneau restait donc `Collapsed` (mis par `DelReset` à la construction) et le clic sur la croix X n'avait aucun effet visible.

**Correctif.** Ajout de 3 nœuds Set Visibility (Visible) et de 3 Get (Text_DelConfirm, Button_DelYes, Button_DelNo), chaînés après le SetText : SetText -> Visible(Text_DelConfirm) -> Visible(Button_DelYes) -> Visible(Button_DelNo), comme DelAsk dans WBP_PauseMenu. Seul cet asset a été modifié et enregistré, aucun save-all.

**Vérifié (lecture des graphes et de l'arbre de widgets, sans exécution) :**
- Button_Del0..7 : OnClicked -> Set aIdx (0..7, valeurs correctes) -> AskDelete, 8 chaînes complètes.
- aDelName = aPrefix + liste(Manuel, Manuel_2..5, Autosave_0..2)[aIdx], la même liste et le même préfixe que DoesSaveExist/GetSlotInfo/LoadPickedSlot de RefreshLoadRows : même slot.
- Button_DelYes -> DeleteSlot(aDelName) -> DelReset -> RefreshLoadRows ; Button_DelNo -> DelReset ; DelReset -> 3 Set Visibility Collapsed, chaîne complète.
- Text_DelConfirm, Button_DelYes et Button_DelNo sont enfants de LoadBox, lui-même dans LoadPanel (ZOrder 5, Collapsed jusqu'à Button_OpenLoad qui le passe en Visible). Ils sont sous les lignes, pas masqués par un parent Collapsed, et sont en Visible dans l'éditeur.
- RefreshLoadRows : le SizeBox SB_DelN (qui contient Button_DelN) est activé selon DoesSaveExist, donc la croix n'est pas désactivée à tort pour une ligne existante.
- Aucun nœud inutilisé (unusedOnly = 0) ; pas d'autre `then` exec orphelin hormis les fins de chaîne normales. Compilation : UpToDate, 0 erreur, 0 avertissement (réponse de l'outil).

**NON vérifié :**
- Aucun test en jeu (PIE interdit) : l'affichage réel du panneau, sa position à l'écran et le clic sur Oui/Non restent à confirmer par l'utilisateur.
- `aPrefix` n'est jamais défini dans l'EventGraph (défaut vide) : cohérent entre affichage et suppression, mais à confirmer que c'est voulu (nom de slot réel = "Manuel", etc.).
- Contrairement à DelAsk du menu pause, AskDelete n'a pas de Branch(DoesSaveExist) : la croix est désactivée si la save n'existe pas, donc non ajouté.
- L'ordre Z entre le panneau et d'éventuels autres widgets ajoutés au viewport n'a pas été examiné.
