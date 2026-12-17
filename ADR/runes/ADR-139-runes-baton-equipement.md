# ADR-139 — Runes : fabrication, équipement sur le bâton, sorts verrouillés

- **Statut** : implémenté (première version), testé en partie en PIE ; à confirmer clavier/souris en main
- **Date** : 2026-12-17
- **Fonctionnalité** : runes / bâton (`ADR/runes/`)
- **Tâches roadmap** : non rattachée (demande directe)
- **Complète** : ADR-136 (bâton), ADR-137 (table de craft), ADR-138 (suivi de quête)

## Contexte
Les sorts ne doivent marcher qu'avec le bâton. Le joueur commence sans rune : il en grave une à la table de craft, puis l'équipe sur le bâton à une table des runes. Avant ce changement, `BP_Staff.EquippedRunes` valait `Harvest, EnergyTransfer` par défaut : les sorts marchaient d'office, même avec le bâton masqué.

## Décision
- Récolte et Transfert passent tous les deux par `BP_Staff.GetActiveRune`. Le verrou est donc la liste `BP_Staff.EquippedRunes` : vide par défaut, puis recopiée depuis `BPC_Quest.EquippedRunes` uniquement si le joueur a reçu (ou possède) le bâton.
- Barre de runes masquée tant que la liste du bâton est vide.
- **Possédée** : la rune est ajoutée définitivement à `OwnedRunes` dès que l'objet (`Rune_Harvest` / `Rune_EnergyTransfer`) est détecté sur le joueur. Fabriquer n'équipe pas.
- **L'objet rune reste dans l'inventaire.** Équiper / Retirer ne fait que modifier la liste : rien n'est consommé ni rendu, donc pas de perte, pas de doublon, pas de cas « inventaire plein ».
- **Table des runes** : aucune n'existait. `BP_RuneTable` est un enfant de `BP_CraftTable` avec `bRuneMode = true` ; il réutilise sa fenêtre, avec Équiper / Retirer à la place de Fabriquer. Le cast existant de la touche E fonctionne sans modifier le personnage.
- **Anciennes sauvegardes** : si la clé `Quest.OwnedRunes` est absente et que (intro faite, ou bâton reçu, ou bâton dans l'inventaire, ou tier >= 1), Récolte + Transfert sont données possédées et équipées. Sinon, rien.

## Réalisation
Blueprints uniquement, aucun C++.

- `/Game/Blueprint/Quest/BPC_Quest` : variables `OwnedRunes`, `EquippedRunes` (Array<String>, valeurs `"Harvest"` / `"EnergyTransfer"`), `aRune`, `RuneMsg` ; fonctions `SyncRunes` (appelée en fin d'`UpdateStaffVisual`, timer 0,25 s), `ToggleEquipRune`, `SaveRunes` (début de `WriteToSave`), `LoadRunes` (dans `ReadFromSave`, avant `OnQuestChanged`). Clés `Quest.OwnedRunes`, `Quest.EquippedRunes`.
- `/Game/Blueprint/Tool/BP_Staff` : défaut d'`EquippedRunes` vidé.
- `/Game/Blueprint/Craft/BP_CraftTable` : `bRuneMode`, `TableMsg`, fonction `ToggleRow`.
- `/Game/Blueprint/Craft/WBP_HandCraftRow` : fonction `RuneRefresh`, branche `bRuneMode` sur le clic.
- `/Game/Blueprint/Craft/BP_RuneTable` : nouveau.
- `Lvl_FirstPerson` : un acteur `TableDesRunes` en (-880, -470, 45), seul son acteur externe a été enregistré.

### API pour la suite (sur `BPC_Quest`)
| Besoin | Comment |
|---|---|
| Rune X possédée ? | `OwnedRunes` Contains `"Harvest"` / `"EnergyTransfer"` |
| Rune X équipée ? | `EquippedRunes` Contains `"Harvest"` / `"EnergyTransfer"` |
| Bâton reçu ? | `bStaffReceived` (ou `HasStaff`) |
| Équiper / retirer | écrire `aRune`, appeler `ToggleEquipRune`, message dans `RuneMsg` |
| Changements | `OnQuestChanged` : diffusé à l'acquisition d'une rune, à chaque équipement/retrait, et après un chargement |

## Vérifications
PIE sur `Lvl_FirstPerson`, autosave arrêtée. Placement du joueur, intro (`CompleteIntro`), don (`TryGiveStaff`) et craft (`TryCraft`) faits par script ; clic gauche et E simulés ; boutons par `widget_click`.

| Cas | Résultat |
|---|---|
| Partie neuve, sans bâton, clic gauche sur une zone minable | listes vides, aucun mana dépensé |
| Bâton reçu, aucune rune, clic gauche | liste du bâton vide, pas de récolte |
| Récolte fabriquée, non équipée, clic gauche | possédée = `[Harvest]`, liste du bâton vide, pas de récolte (mana resté à 100) |
| E sur la table des runes | fenêtre ouverte : Récolte « Possédée, non équipée » + Équiper ; Transfert « Pas encore fabriquée », bouton désactivé |
| Clic Équiper | « Rune équipée sur le bâton. », bouton devenu Retirer, barre `[ Harvest ]` |
| Clic Fermer | fenêtre fermée, curseur masqué |
| Rune équipée, clic gauche 4 s | récolte : 50 mana dépensés, 8 CopperOre en inventaire |
| Slot temporaire, chargé dans une nouvelle session de Play | possédée et équipée = `[Harvest]`, bâton synchronisé, bâton reçu |
| `Manuel.sav` chargée en lecture seule | les deux runes possédées, équipées et présentes sur le bâton ; table des runes présente |
| Log de la session | aucun `Accessed None` |

Slot temporaire supprimé, Play arrêté, aucun package non sauvegardé. `Manuel.sav` (3329 octets) et `Autosave_0.sav` (6086 octets) : même taille et même date de modification qu'au début.

## Limites
- Non testé : clic sur **Retirer** ; Transfert d'énergie en jeu sur une machine (même verrou, non rejoué) ; touches 1-9 et molette avec 0 rune ; récolte effective après chargement de `Manuel.sav` (seul l'état a été vérifié) ; `Autosave_0.sav`.
- Non testé après ce changement : clic sur Fabriquer à la table de craft (seul `TryCraft` a été appelé), construction, E sur mage / caisse / machines, inventaire. Le personnage n'a pas été modifié.
- Non testé : vrai clavier/souris, redémarrage, build packagé. Aspect visuel non regardé en capture.
- La fenêtre de la table des runes garde le titre « Table de craft » et le gabarit des recettes (icônes d'ingrédients).
- Table : cube placeholder avec matériau par défaut, qui s'enfonce dans le terrain.
- `SyncRunes` connaît les deux runes en dur, et la correspondance ligne -> rune est « nom de ligne sans `Rune_` » : une nouvelle rune demande d'étendre les deux.
- Synchronisation par timer : jusqu'à 0,25 s entre la réception du bâton et l'activation.
- Une ancienne sauvegarde avec intro faite ou bâton reçu mais sans progression reçoit aussi les deux runes.

## Reste à faire
- Dialogues du mage (présentation de la table des runes) et étapes de quête « graver » / « équiper ».
- **Risque de softlock sur la pierre et le bois** : le personnage démarre avec 100 pierres, 100 bois, 0 minerai de fer. Les deux seules `BP_MinableArea` du niveau donnent du fer et du cuivre ; aucune source de pierre ou de bois récoltable au bâton n'a été vue. Les deux runes coûtent 10 pierres au total, il en reste 90, alors que la livraison tier 0 en demande 95. Et si le joueur dépense sa pierre ou son bois (construction) avant de graver Récolte, il ne peut plus la graver.
- Test manuel clavier/souris.
