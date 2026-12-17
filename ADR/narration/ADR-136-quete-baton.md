# ADR-136 — Quête initiale : le vieux mage donne le bâton runique

- **Statut** : implémenté (première version), testé en PIE avec E simulée et `widget_click` ; à confirmer clavier/souris en main
- **Date** : 2026-12-17
- **Fonctionnalité** : narration (`ADR/narration/`)
- **Tâches roadmap** : non rattachée (demande directe)
- **Complète** : ADR-133, ADR-134, ADR-135

## Contexte
Le GDD fait recevoir le bâton au tier 0 des mains du vieux mage. Dans le projet, le bâton existait déjà (`BP_Staff`, ligne `OmniStaff` de `DT_Items`), mais le personnage le recevait d'office au `BeginPlay` : acteur en main + objet ajouté à `Inventory`.

## Décision
- L'objet `OmniStaff` n'est plus donné au `BeginPlay` ; il est donné par le mage, sur la dernière ligne de l'intro. Si l'intro est déjà faite, il est donné à la prochaine ouverture du dialogue.
- Don unique, gardé par `bStaffReceived` (sauvegardé). Si `Inventory` contient déjà un `OmniStaff` (anciennes sauvegardes), le drapeau passe à vrai sans rien ajouter. Inventaire plein : rien n'est ajouté, le drapeau reste faux, message affiché, nouvel essai à la conversation suivante.
- Rien n'est verrouillé derrière le bâton : `BP_Staff` est toujours créé et affecté à `ObjectInHand` comme avant. Il est seulement **masqué** tant que le joueur n'a ni le drapeau ni l'objet.
- L'étape de quête n'est pas stockée : elle est dérivée de l'état existant.

## Réalisation
Blueprints et DataTable uniquement. Aucun C++, aucune modification de niveau.

- `/Game/Blueprint/Quest/BPC_Quest` : `bStaffReceived` (clé `Quest.StaffReceived`, absente = faux), `HasStaff`, `TryGiveStaff`, `GetCurrentStep`, maps `StepTitles` / `StepObjectives`, `UpdateStaffVisual` (timer 0,25 s lancé au `BeginPlay`).
- `/Game/Blueprint/Quest/WBP_MageDialogue` : fonction `MajBaton`, appelée à la fin de `Rafraichir` ; ajoute le message de réception (ou d'inventaire plein) sous la réplique.
- `/Game/Data/DT_MageDialogues` : ligne `Intro_07_PROV` (texte provisoire, inventé).
- `/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter` : la sortie `then_1` de la Sequence du `BeginPlay` saute l'ajout d'`OmniStaff` et va directement aux autres objets de départ. L'ancien nœud est laissé débranché, rien n'est supprimé.
- `/Game/Blueprint/Quest/BP_OldMage` : le test `IsValid AND IsInViewport` est remplacé par deux Branch (corrige l'`Accessed None ... DialogueWidget` noté en ADR-135).
- Carnet (J) : non modifié (« Va parler au vieux mage. » puis objectifs, déjà cohérent).

### API pour la suite
| Élément | Détail |
|---|---|
| Ligne de l'objet | `OmniStaff` (`DT_Items`, pile de 1) |
| Drapeau | `BPC_Quest.bStaffReceived` (lecture) |
| Don | `TryGiveStaff() -> Message: String` (idempotent ; chaîne vide si déjà donné ou déjà possédé) |
| Étape courante | `GetCurrentStep() -> StepId: Name, Title: Text, Objective: Text` |
| Changements | se lier à `OnQuestChanged` puis relire `GetCurrentStep` |

Étapes, dans l'ordre : `TalkToMage` (intro non faite), `ReceiveStaff` (intro faite, pas de bâton), `Tier0Delivery`, `Tier1Delivery`, `Finished` (tier >= 2). Textes dans les valeurs par défaut de `StepTitles` / `StepObjectives`, clé = `StepId`. « Bâton reçu » = toute étape après `ReceiveStaff`.

**Insérer « fabrique ta première rune »** : (1) ajouter un bool sauvegardé, par ex. `bFirstRuneCrafted`, qui diffuse `OnQuestChanged` quand il change ; (2) ajouter la clé, par ex. `CraftFirstRune`, dans les deux maps ; (3) dans `GetCurrentStep`, intercaler un `SelectString` entre la sortie du Select de tier (celui dont A = `Tier0Delivery`) et l'entrée `A` du Select piloté par `bStaffReceived` : faux -> `CraftFirstRune`, vrai -> la chaîne existante. Penser aux sauvegardes déjà au tier >= 1.

**Affichage HUD** : lire `GetCurrentStep` à la création du widget et à chaque `OnQuestChanged` (aussi diffusé après un chargement). Aucune logique de quête à dupliquer.

## Vérifications
PIE sur `Lvl_FirstPerson`, autosave arrêtée. Placement du joueur et certains états posés par Python.

| Cas | Comment | Résultat |
|---|---|---|
| Partie neuve | lecture de l'état | pas d'`OmniStaff`, bâton masqué, étape `TalkToMage` |
| Intro complète | E simulée, « Suivant » par `widget_click` | 7e ligne + « Bâton runique reçu ! » (capture regardée) ; 1 bâton, visible, étape `Tier0Delivery` |
| Second appel du don | `TryGiveStaff` | message vide, toujours 1 bâton |
| Livraison | `DeliverFromInventory` | pierres et planches prises, bâton conservé |
| Slot temporaire | sauvegarde, puis deux chargements | drapeau vrai, 1 bâton |
| Intro déjà faite, sans bâton, inventaire plein | état posé par script, E simulée | message « Ton inventaire est plein... », pas de don |
| Même cas, une case libérée | E simulée | « Bâton runique reçu ! », 1 bâton |
| Étapes tier 1 et 2 | `SetCurrentTier` | `Tier1Delivery`, `Finished` |
| `Manuel.sav` chargée en lecture seule (possède déjà le bâton) | chargement puis `TryGiveStaff` | pas de doublon, drapeau passé à vrai |
| `Accessed None` | recherche dans le log de la session de Play | aucune occurrence |

Slot temporaire supprimé, Play arrêté, aucun package non sauvegardé. `Manuel.sav` (3329 octets) et `Autosave_0.sav` (6086 octets) : même taille et même date de modification qu'au début.

## Limites
- Non testé : vrai clavier/souris (AZERTY), vrai double-clic à la souris (seul l'appel répété du don a été testé), nouvelle partie depuis le menu principal, menu Charger / F9, redémarrage du jeu, build packagé.
- Non testé : récolte à la main en Play, avec bâton masqué ou visible (la logique d'utilisation n'a pas été modifiée), et aspect du bâton dans la fenêtre d'inventaire (`OmniStaff` n'a pas d'icône).
- Non testé : réception d'`OnQuestChanged` par un widget abonné.
- Le masquage est purement visuel : avant de parler au mage, les sorts restent utilisables avec un bâton invisible, et la barre de runes reste affichée.
- Jeter ou ranger le bâton après l'avoir reçu ne le masque pas et ne permet pas d'en obtenir un second.
- **Non corrigé, reproduit ici** : la première E simulée après fermeture du dialogue par `widget_click` ne le rouvre pas, la suivante oui. Cause non recherchée.
- Deux exports de lecture sont restés dans `Saved/Temp/MCP_Python/` (`char_export.copy`, `x_export.copy`), hors contenu du jeu.

## Reste à faire
- Test manuel clavier/souris.
- Table de craft manuelle + étape « première rune », puis suivi de quête au HUD (tâches suivantes).
- Icône d'`OmniStaff`, textes définitifs.
- Décider si la barre de runes et les sorts doivent attendre la réception du bâton.
