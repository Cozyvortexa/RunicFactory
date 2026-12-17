# ADR-140 — Introduction du mage : bâton, gravure d'une rune, table des runes

- **Statut** : implémenté (première version), testé en PIE avec E simulée et clics de boutons simulés ; à confirmer clavier/souris en main
- **Date** : 2026-12-17
- **Fonctionnalité** : narration (`ADR/narration/`)
- **Tâches roadmap** : non rattachée (demande directe)
- **Complète** : ADR-133, ADR-136, ADR-137, ADR-138, ADR-139

## Contexte
Les sorts ne marchent qu'avec le bâton et une rune équipée (ADR-139). Le vieux mage doit l'expliquer : le bâton sert à récolter, mais il faut d'abord graver un sort sur une rune, puis l'équiper à la table des runes, qui sert aussi à changer les runes équipées.

## Décision
- Les textes restent dans `DT_MageDialogues` (provisoires, suffixe `_PROV`).
- L'étape reste dérivée de l'état déjà sauvegardé (`OwnedRunes`, `EquippedRunes`, tier, livraisons). Aucune nouvelle clé de sauvegarde.
- Pendant `ReceiveStaff`, `CraftFirstRune` et `EquipFirstRune`, le mage joue `Rappel_<StepId>` ; sinon `Rappel_T<tier>`.
- L'indication de première récolte est fusionnée dans l'objectif de `Tier0Delivery` (pas d'étape en plus).

## Réalisation
Blueprints et DataTable uniquement. Aucun C++, aucune modification de niveau, `DT_TierObjectives` non touchée.

- `/Game/Data/DT_MageDialogues` : `Intro_06..08` remplacées, `Rappel_T0_03` remplacée, 3 lignes ajoutées (`Rappel_ReceiveStaff`, `Rappel_CraftFirstRune`, `Rappel_EquipFirstRune`).
- `/Game/Blueprint/Quest/BPC_Quest` :
  - `GetCurrentStep` : après le bâton, si tier > 0, ou une quantité livrée > 0, ou Récolte équipée -> étape de livraison ; sinon Récolte possédée -> `EquipFirstRune` ; sinon `CraftFirstRune`. `bRuneCrafted` ne sert plus à ce choix.
  - Correction : « livraisons commencées » testait la taille de la map `Delivered`, or un chargement remplit la map avec des zéros ; toute partie rechargée sautait donc les étapes de rune. Le test porte maintenant sur la valeur maximale (> 0).
  - `StepTitles` / `StepObjectives` : nouveaux textes et clé `EquipFirstRune`.
- `/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter` : le template du composant `Quest` avait sa propre copie de ces deux maps ; elles ont été réalignées sur `BPC_Quest`. **À savoir : changer ces textes demande de changer les deux.**
- `/Game/Blueprint/Quest/BP_OldMage` : appel de `GetCurrentStep` dans `OpenDialogue` pour choisir la séquence de rappel.
- `/Game/Blueprint/Craft/WBP_HandCraft` : au `Construct`, si `Table.bRuneMode`, titre « Table des runes ».

## Vérifications
PIE sur `Lvl_FirstPerson`, autosave arrêtée. Joueur téléporté par Python ; ouvertures par E simulée (parfois une seconde frappe après fermeture d'une fenêtre par script, défaut déjà noté en ADR-136) ; boutons pressés par `widget_click` ou par diffusion de leur `OnClicked`.

| Cas | Résultat |
|---|---|
| Partie neuve | aucune rune possédée ni équipée, étape `TalkToMage` |
| E sur le mage, 8 répliques | nouveaux textes dans l'ordre, « Bâton runique reçu ! » sur la dernière |
| Fermer | bâton reçu, étape `CraftFirstRune`, suivi « Graver un sort » |
| E sur le mage à cette étape | « Ton bâton est encore muet. Grave d'abord... » |
| E sur la table de craft, clic Fabriquer (Récolte) | titre « Table de craft », rune possédée non équipée, étape `EquipFirstRune` |
| E sur la table des runes, clic Équiper | titre « Table des runes », Récolte sur le bâton, étape `Tier0Delivery`, suivi mis à jour sans rien rouvrir |
| Clic gauche sur un gisement | récolte (minerai de cuivre ajouté, mana dépensé) |
| Clic Retirer | liste du bâton vide, étape `EquipFirstRune` ; clic gauche 3 s : mana et minerai inchangés |
| Slot temporaire (Récolte possédée, non équipée) sauvé puis chargé, après la correction | étape `EquipFirstRune` malgré la map de livraisons remplie de zéros |
| E sur le mage à `EquipFirstRune` | « Belle gravure. Mais une rune dans ta poche... » |
| 1 pierre livrée (`AddDelivered`), rune non équipée | étape `Tier0Delivery` |
| `SetCurrentTier(1)`, rune non équipée | étape `Tier1Delivery` |
| `Manuel.sav` chargée en lecture seule (aucune clé de quête) | chargement réussi, deux runes possédées et équipées, étape `TalkToMage` |

Slot temporaire supprimé, Play arrêté, aucun package non sauvegardé. `Manuel.sav` (3329 octets) et `Autosave_0.sav` (6086 octets) : même taille et même date de modification qu'au début.

## Limites
- Non testé : vrai clavier/souris (AZERTY), nouvelle partie depuis le menu principal, menu Charger / F9, redémarrage, build packagé, rendu visuel en capture (longueur des répliques à l'écran).
- Non testé : E sur une machine ou une caisse au sol après ce changement ; `Rappel_ReceiveStaff` en jeu (inventaire plein) ; `Rappel_T0_03` affichée ; le carnet J ouvert (il lit le même `GetCurrentStep`) ; `Autosave_0.sav`.
- Le parcours mage -> Retirer a été joué avant la correction du test des livraisons ; après la correction, les étapes ont été revérifiées par chargement et appels de fonctions, pas en rejouant tout le parcours.
- `Manuel.sav` n'a pas de clés de quête : elle reprend à `TalkToMage` avec ses runes déjà équipées, et l'intro lui dira quand même de graver Récolte. Après l'intro, l'étape dérivée est la livraison.
- Les répliques disent « 100 pierres » alors que `DT_TierObjectives` en demande 95 (écart antérieur, non modifié).

## Reste à faire
- Test manuel clavier/souris, relecture des textes provisoires.
- **Risque de softlock (ADR-139, toujours ouvert)** : aucune source de pierre ou de bois récoltable au bâton n'a été vue. Si le joueur dépense sa pierre ou son bois avant de graver Récolte, il ne peut plus la graver. Et après les deux runes (10 pierres), il reste 90 pierres pour une livraison tier 0 qui en demande 95.
