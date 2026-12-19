# ADR-169 — Suppression d'une sauvegarde (menu pause et menu principal)

- **Statut** : PARTIEL. Révision 18/12 : `WBP_PauseMenu` passe au bouton ✕ par ligne (compilé 0 erreur / 0 avertissement, sauvegardé) ; `WBP_MainMenu` reste en mode suppression (modifié par un autre agent, non touché ici) ; AUCUN test en jeu, aucune capture.
- **Date** : 2026-12-18
- **Fonctionnalité** : sauvegarde (`ADR/sauvegarde/`)
- **Tâches roadmap** : M27
- **Complète** : ADR-145, ADR-146, ADR-147, ADR-148
- **Suite** : [ADR-170](ADR-170-autosaves-listees-et-textes-pause.md) (listes à 8 lignes avec Autosave_1/2, soumises au même mode suppression ; textes de pause)

## Contexte
Pouvoir supprimer une sauvegarde (corrompue comprise) avec confirmation. Constats de lecture :
- `URunicSaveSubsystem::DeleteSlot(SlotName)` et `DoesSaveExist` existent déjà (`SaveSystem.h`) : aucun C++.
- `WBP_SaveMenu` est le menu F10 à emplacement unique (`Manuel`) : non modifié. Les listes à emplacements sont dans `WBP_PauseMenu` (`SavePanel`, `RefreshSlotRows`, `SlotRowClicked`) et `WBP_MainMenu` (`LoadPanel`, `RefreshLoadRows`, `LoadPickedSlot`).

## Décision
Mode suppression plutôt qu'un bouton par ligne (les lignes sont des boutons à 6 index, sans place pour un second bouton sans refonte) :
- Bouton « Supprimer... » (`Button_DelMode`) sous la liste : bascule `aDelMode` ; le titre devient « Supprimer : choisir une sauvegarde ».
- En mode suppression, cliquer une ligne ne charge/sauvegarde pas : si `DoesSaveExist(nom)` (vrai aussi pour une save corrompue), le nom est mémorisé dans `aDelName` et la confirmation s'affiche : « Supprimer cette sauvegarde ? » + `Button_DelYes` « Oui, supprimer » / `Button_DelNo` « Non ». Ligne vide : rien.
- « Oui » : `DeleteSlot(aDelName)` -> `DelReset` -> `RefreshSlotRows` / `RefreshLoadRows` (la ligne redevient « Vide »). « Non » : `DelReset`.
- `DelReset` (événement personnalisé) : `aDelMode` = faux, masque confirmation, Oui, Non. Appelé au `Construct` et sur « Retour » (le mode ne persiste pas).
- Emplacement courant supprimé (ADR-146) : aucun code ajouté. Par construction d'ADR-146, « Reprendre » ne charge l'emplacement courant que « s'il existe », sinon `Manuel`, et est grisé si aucun n'existe ; « Retour au menu » réécrit l'emplacement courant (le recrée). Déduit de la lecture de l'ADR, non vérifié.

## Réalisation
| Élément | Fait | Vérifié |
|---|---|---|
| `WBP_PauseMenu` : 4 widgets, variables `aDelMode`/`aDelName`, `DelReset`, 3 handlers, aiguillage dans `SlotRowClicked` | oui | compilé 0 erreur, sauvegardé (retour de l'outil) |
| `WBP_MainMenu` : idem, aiguillage dans `LoadPickedSlot` | oui | compilé 0 erreur, sauvegardé |
| Mise en page (position/taille des nouveaux boutons) | NON | NON (aucune capture) |
| Masquage initial de la confirmation | via `DelReset` au `Construct` | NON vu en jeu |
| Suppression réelle, rafraîchissement, annulation | oui (câblage) | NON testé en jeu |
| Save corrompue | `DoesSaveExist` ne lit pas le contenu | NON testé ; `DeleteSlot` (C++) non relu |
| Emplacement courant supprimé | pas de code | NON testé |
| `WBP_SaveMenu` | non modifié | sans objet |

## Limites honnêtes
- Rien n'a été lancé (pas de PIE, consigne). Aucune sauvegarde de l'utilisateur touchée.
- Les nouveaux widgets sont ajoutés en fin de colonne (après « Retour »), sans mise en forme : ordre et style à revoir visuellement.
- Pas de bouton par ligne : un mode suppression à deux temps.
- Le mode suppression s'applique aussi aux lignes « Sauvegarde auto » (3 depuis l'ADR-170). Dans le menu pause en mode Sauvegarder, cette ligne est masquée (ADR-145).
- « Reprendre » / « Charger une partie » du menu principal ne sont pas re-grisés après une suppression (l'état est calculé à la construction) : non vérifié.

## Reste à faire
Capture et test en Play avec un préfixe de test (`aPrefix`) : suppression, annulation, ligne vide, save corrompue (après ADR-147 compilé), emplacement courant supprimé puis « Retour au menu » et « Reprendre ».

## Révision 18/12 : bouton ✕ par ligne (`WBP_PauseMenu` uniquement)
**Décision** : le mode suppression est remplacé. Chaque ligne de `SaveRows` devient une `HorizontalBox` `DelRow0..7` : `DelBox_i` (SizeBox 44x44) > `Button_Del_i` > `Text_Del_i` (« X », Center/Center, justify center) à GAUCHE, puis `Button_Slot_i` (index 1). « X » plutôt que « ✕ » : glyphe absent de la police par défaut, risque de carré vide.
- Clic sur ✕ : `aIdx` = i, événement `DelAsk` : réutilise `DoesSaveExist` + `Set aDelName` + panneau Oui/Non existant ; le texte devient « Supprimer cette sauvegarde ? <titre de la ligne> ». « Oui » : `DeleteSlot(aDelName)` > `DelReset` > `RefreshSlotRows` ; « Non » : `DelReset`. Corrompue : `DoesSaveExist` ne lit pas le contenu, donc supprimable.
- `RefreshSlotRows` : Get Child At(i) > cast `HorizontalBox` > enfant 1 (bouton de slot) pour le texte ; enfant 0 (✕) `SetIsEnabled(DoesSaveExist)` : grisé si ligne vide. Même correction à l'aiguillage de `SlotRowClicked` (nœud lisant le texte de la ligne).
- Visibilité : les `Set Visibility` existants (lignes auto masquées en mode Sauvegarder) visent maintenant la rangée entière, ✕ inclus.
- Retiré : `Button_DelMode`, ses 2 branches d'événement, le Branch `aDelMode` dans `SlotRowClicked` (le clic de ligne = Sauvegarder/Charger uniquement).
**Vérifié** : arbre de widgets relu (outil), compilation 0 erreur / 0 avertissement après chaque lot, asset sauvegardé.
**NON vérifié** : rendu (aucune capture : taille 44x44 vs hauteur de ligne, centrage de « X », padding 5 des lignes 0-5 contre 0 des lignes 6-7 hérité des boutons) ; aucun test en jeu (clic ✕, Oui/Non, suppression réelle, rafraîchissement, ✕ grisé sur ligne vide, lignes auto masquées, save corrompue) ; `DeleteSlot` C++ non relu.
**Limites** : la variable `aDelMode` et son `Set` dans `DelReset` subsistent (inutilisés, inoffensifs) ; `WBP_MainMenu` garde le mode suppression, à aligner ; le nœud « Get Child At » texte dépend de l'ordre ✕=0 / slot=1.

## Nettoyage 19/12 (`WBP_PauseMenu` uniquement)
**Fait** :
- `aDelMode` retiré : une seule référence existait (le nœud `Set aDelMode` de `DelReset`, aucun Get). Nœud supprimé, `DelReset.then` reconnecté directement au `Set Visibility` de `Text_DelConfirm`, puis variable supprimée (0 nœud emporté). `DelReset` masque toujours `Text_DelConfirm`, `Button_DelYes`, `Button_DelNo`. Aucun événement orphelin lié au mode suppression trouvé (`Button_DelMode` déjà retiré le 18/12).
- Padding de `Button_Slot6` et `Button_Slot7` (HorizontalBoxSlot) : 0 -> top 5 / bottom 5, comme `Button_Slot0..5`. `DelRow0..7` ont tous padding 0 (inchangé).
- Compilé 0 erreur / 0 avertissement, sauvegardé (cet asset seul, pas de save-all).
**Vérifié (lecture par l'outil)** : `DelBox0..7` WidthOverride = HeightOverride = 44 ; `Text_Del0..7` en ButtonSlot Center/Center ; justification `Center` lue sur `Text_Del6` et `Text_Del7` ; `aDelMode` absent de la liste des variables ; chaîne `DelReset` relue (3 Set Visibility Collapsed) ; `inspect_graph unusedOnly` ne signale rien lié à la suppression.
**NON vérifié** : rendu (aucune capture) ; justification de `Text_Del0..5` non relue une par une (alignement de slot lu) ; aucun test en jeu (pas de PIE) ; `aDelName` n'est pas remis à vide par `DelReset` (comportement d'origine conservé, la ligne mémorisée est réécrite à chaque `DelAsk`) ; `WBP_MainMenu` non touché (garde le mode suppression).
**Observé hors périmètre** : 2 nœuds sans exec amont, `QuickSaveGame` et `QuickLoadGame` (EventGraph, y=260), non liés à la suppression, laissés tels quels.
