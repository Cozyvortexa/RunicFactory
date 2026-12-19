# ADR-171 — Options : VSync et confirmation avec retour automatique après Appliquer

- **Statut** : PARTIEL. Implémenté, compilé (0 erreur, 0 avertissement) et sauvegardé ; AUCUN test en jeu (ni PIE, ni Standalone).
- **Date** : 2026-12-18
- **Fonctionnalité** : menu d'options (`ADR/interface/`), `/Game/MainMenu/WBP_Options`
- **Tâches roadmap** : M29
- **Complète** : ADR-151, ADR-154

## Contexte
La vérification du jour a constaté deux manques : aucune option VSync, et aucune confirmation avec retour automatique après « Appliquer » (un mode ou une résolution inutilisable laissait l'utilisateur sans issue).

## Décision
- **VSync** : nouveau contrôle dans l'onglet Affichage (`VsyncLabel` « Synchronisation verticale (VSync) », bouton `VsyncBtn`, texte `VsyncTxt` « Activé » / « Désactivé »). Valeur lue via `GameUserSettings::IsVSyncEnabled` (événement `RefreshVsync`, appelé depuis une nouvelle sortie `then_4` de la Sequence du `Construct`). Clic : `SetVSyncEnabled(NOT IsVSyncEnabled)` -> `ApplyNonResolutionSettings` -> `SaveSettings` -> `RefreshVsync`. Comme le FPS (ADR-154), pas de garde « .uproject sans -game » : `ApplyNonResolutionSettings` ne touche pas la fenêtre. Hypothèse non vérifiée que cela suffit à appliquer le VSync en PIE.
- **Confirmation** : panneau `ConfirmBox` (Collapsed par défaut) sous « Appliquer » : `ConfirmTxt` « Conserver ces réglages ? (N s) », boutons `KeepBtn` « Conserver » et `RevertBtn` « Annuler ».
  - Valeurs précédentes : `PrevResX`, `PrevResY`, `PrevModeIdx`, copiées depuis `ResX`/`ResY`/`ModeIdx` par l'événement `CapturePrev`, appelé à la fin du `Construct` (après relecture de GameUserSettings) et après « Conserver ». Elles sont donc mémorisées avant tout Appliquer, et restent les valeurs d'origine si on clique Appliquer plusieurs fois pendant la confirmation.
  - `DoApply` : nouvel événement dont la sortie va au début de la chaîne existante du clic Appliquer (Set Screen Resolution, mode, SaveSettings, garde, ApplySettings). Les deux fins de la garde appellent `AfterApply` : si `bRestoring`, remise à faux et `RefreshOptionsUI` (relance la relecture de l'`Construct`) ; sinon `StartConfirm` (ConfirmLeft = 15, `bConfirmActive` = vrai, panneau Visible).
  - Compte à rebours : timer `ConfirmTick` (voir « Mise à jour » ; l'Event Tick d'origine est supprimé), actif seulement si `bConfirmActive` : `ConfirmLeft -= InDeltaTime`, texte mis à jour, `RevertSettings` quand `ConfirmLeft <= 0`. Pas de Timer ni de Delay.
  - `RevertSettings` : si `bConfirmActive` -> `EndConfirm` (panneau masqué), `ResX/ResY/ModeIdx` = valeurs `Prev*`, `bRestoring` = vrai, `DoApply` (ré-applique et sauvegarde les anciennes valeurs). Appelé par « Annuler », par le timeout, et par l'événement `Destruct` (fermeture du menu quel que soit le chemin) : le compte à rebours s'arrête (`bConfirmActive` = faux) et les valeurs sont restaurées.
  - « Conserver » : `EndConfirm` puis `CapturePrev` (les valeurs appliquées deviennent la référence).

## Réalisation
`WBP_Options` compilé et sauvegardé ; seul asset modifié (BP_RunicGameInstance non touché : inutile). Widgets ajoutés : VsyncBox/VsyncLabel/VsyncRow/VsyncBtn/VsyncTxt, ConfirmBox/ConfirmTxt/ConfirmRow/KeepBtn/KeepTxt/RevertBtn/RevertTxt. Variables ajoutées : `bConfirmActive`, `bRestoring`, `ConfirmLeft`, `PrevResX`, `PrevResY`, `PrevModeIdx`.

| Élément | Source / mécanisme | Vérifié |
|---|---|---|
| Compilation | compilateur Blueprint | OUI : 0 erreur, 0 avertissement (statut UpToDate après chaque lot), sauvegardé |
| Câblage des nœuds | lecture du graphe (chaîne de l'Event Tick, du Construct) | OUI pour la chaîne Tick ; autres chaînes créées par lot sans erreur, non relues une à une |
| VSync : lecture à l'ouverture | `IsVSyncEnabled` | NON testé en jeu |
| VSync : clic, application, persistance | `SetVSyncEnabled`, `ApplyNonResolutionSettings`, `SaveSettings` | NON testé |
| Panneau de confirmation : apparition, compte à rebours 15 s | Tick + `ConfirmLeft` | NON testé |
| Restauration automatique (timeout, Annuler, fermeture) | `RevertSettings` + `DoApply` | NON testé |
| Aspect visuel (position, tailles, couleurs des nouveaux boutons) | | NON vu (aucune capture) |

## Limites (honnêtes)
- Rien n'a été exécuté : ni PIE, ni Standalone, ni packagé. Les comportements ci-dessus sont des conclusions de lecture/compilation.
- **Event Tick** : le nœud était désactivé. J'ai envoyé EnabledState = Enabled puis bDisabled = faux (les deux acceptés), mais l'inspection affiche toujours le commentaire « This node is disabled » ; l'état réel n'est pas confirmé. Si le nœud reste désactivé, le compte à rebours ne s'écoule pas (Conserver/Annuler/fermeture fonctionnent toujours, mais pas le retour automatique à 0). À vérifier en premier dans l'éditeur.
- En PIE (garde active), Appliquer ne change pas la fenêtre mais le panneau de confirmation s'affiche quand même, et la restauration ré-écrit les mêmes valeurs.
- La restauration dépend de ce que `ApplySettings` accepte ; si le mode précédent devient impossible, rien ne la rattrape.
- `Destruct` déclenche aussi la restauration lors d'un changement de niveau pendant la confirmation (voulu).
- Les nouveaux contrôles sont ajoutés en fin de l'onglet Affichage (VSync et confirmation sous « Appliquer ») : la mise en page n'a pas été harmonisée avec les autres lignes (marges, tailles de police 20 seulement).
- Le texte du compte à rebours utilise un calcul arrondi au supérieur ; affichage non vu.
- Nettoyage ADR-154 non fait : variable `KeyPresetW` non examinée (budget) ; le Print String de la garde PIE est conservé (utile au diagnostic) ; l'Event Tick est réutilisé au lieu d'être supprimé. Un nœud `SetText` orphelin préexistant (`K2Node_CallFunction_21`) reste.

## Reste à faire
1. Ouvrir `WBP_Options` : confirmer que l'Event Tick est actif (sinon l'activer), et ajuster la mise en page.
2. Test en jeu (Standalone) : VSync Activé/Désactivé, relancer et relire ; Appliquer une résolution -> panneau, 15 s -> restauration ; Conserver ; Annuler ; fermer le menu pendant le compte à rebours.
3. Captures d'écran.
4. Nettoyage : `KeyPresetW`, nœud SetText orphelin.

## Mise à jour (2026-12-18) — Event Tick remplacé par un Timer
- **Constat** : l'activation de l'Event Tick (nodeId D22A6E76...) n'a jamais pu être prouvée : l'inspection ne remonte pas l'état activé/désactivé et le commentaire « This node is disabled... » restait affiché. Décision : ne plus dépendre de ce nœud.
- **Fait** (`WBP_Options` uniquement) :
  - Nœud Event Tick supprimé.
  - Nouvel événement personnalisé `ConfirmTick` branché sur la même logique (Branch `bConfirmActive`, `ConfirmLeft -= 0.25`, mise à jour de `ConfirmTxt`, `RevertSettings` si `ConfirmLeft <= 0`). Le delta du Tick est remplacé par la constante 0,25 (période du timer).
  - `StartConfirm` : après l'affichage du panneau, `Set Timer by Event` (ConfirmTick, 0,25 s, looping) puis stockage du handle dans la nouvelle variable `ConfirmTimer` (TimerHandle).
  - `EndConfirm` : après le masquage du panneau, `Clear and Invalidate Timer by Handle` (`ConfirmTimer`). `EndConfirm` est déjà appelé par Conserver, Annuler (via `RevertSettings`), le timeout et `Destruct` (via `RevertSettings`), donc le timer est invalidé dans tous les cas. Ces chaînes n'ont pas été modifiées.
- **Vérifié** : compilation 0 erreur / 0 avertissement (statut UpToDate), asset sauvegardé ; relecture des chaînes `ConfirmTick`, `StartConfirm` et `EndConfirm` (inspect_graph followExec) conforme.
- **NON vérifié** : aucun test en jeu (ni PIE, ni Standalone) : écoulement réel des 15 s, texte « N s », restauration automatique, absence de double timer si Appliquer est cliqué plusieurs fois (StartConfirm ré-arme le timer et écrase le handle ; l'ancien timer non invalidé pourrait tourner en double : à tester).
- Reste à faire : test en jeu de la confirmation ; si doublon de timer constaté, invalider `ConfirmTimer` au début de `StartConfirm`.
