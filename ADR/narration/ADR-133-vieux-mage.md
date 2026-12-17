# ADR-133 — Vieux mage : PNJ, dialogues et état de la quête principale

- **Statut** : implémenté (première version), testé en PIE avec la touche E simulée ; à confirmer clavier/souris en main
- **Date** : 2026-12-17
- **Fonctionnalité** : narration (`ADR/narration/`)
- **Tâches roadmap** : M21
- **Complète** : ADR-096, ADR-123 (valeurs globales de sauvegarde), ADR-132 (touche E)

## Contexte
Le GDD prévoit un vieux mage qui confie la quête principale au tier 0 (canon orbital, satellite) et à qui le joueur apporte 100 pierres, 60 planches et 40 minerais de fer. Il n'existait ni PNJ, ni dialogue, ni état de quête. Les deux tâches suivantes (carnet d'objectifs, puis livraison à la main et validation du tier) doivent partager le même état.

## Décision
- L'état de quête est tenu à un seul endroit : le composant `BPC_Quest`, ajouté au joueur sous le nom `Quest`.
- Il se sauvegarde lui-même en se liant à `OnBeforeSave` / `OnLoadFinished` de `URunicSaveSubsystem`, via les valeurs globales. Aucun C++, pas de changement de `SaveVersion`, handlers de sauvegarde du personnage inchangés. Clé absente (ancienne sauvegarde) = valeur par défaut.
- Le mage n'implémente pas `ISaveableActor` : le chargement ne le détruit pas et ne le recrée pas.
- Les textes sont dans une DataTable. Le mage joue la séquence `Intro` tant que `bIntroDone` est faux, puis la séquence `Rappel_T<CurrentTier>`.

## Réalisation
Créés :
- `/Game/Data/S_MageDialogueLine` (colonnes `Sequence` : Name, `Texte` : Text).
- `/Game/Data/DT_MageDialogues` : 6 lignes `Intro`, 2 lignes `Rappel_T0`, affichées dans l'ordre de la table. **Tous les textes sont inventés et provisoires** (suffixe `_PROV` dans le nom de ligne) ; seuls le principe de la quête, les quantités du tier 0 et les deux runes viennent du GDD. Les quantités sont écrites en dur dans le texte.
- `/Game/Blueprint/Quest/BPC_Quest` (ActorComponent).
- `/Game/Blueprint/Quest/BP_OldMage` (Actor : capsule bloquante + `SKM_Quinn_Simple` en `MM_Idle`, événement `OpenDialogue(Player)`).
- `/Game/Blueprint/Quest/WBP_MageDialogue` (nom, texte, bouton « Suivant » puis « Fermer »).

Modifiés :
- `BP_FirstPersonCharacter` : composant `Quest` ; dans la chaîne E existante, sortie `CastFailed` (jusque-là non câblée) de `Cast To BP_GroundCrate` -> `Cast To BP_OldMage` -> `OpenDialogue(self)`. Aucun nœud existant supprimé.
- `Lvl_FirstPerson` : un seul acteur externe ajouté et sauvegardé, `BP_OldMage` en (-700, -600, 97), sur le sol près du `PlayerStart`.

### API
| Élément | Détail |
|---|---|
| Accès | `Player.GetComponentByClass(BPC_Quest)` |
| Variables (lecture) | `bIntroDone` (bool, false), `bQuestAccepted` (bool, false), `CurrentTier` (int, 0) |
| `CompleteIntro()` | met `bIntroDone` et `bQuestAccepted` à vrai, diffuse `OnQuestChanged` |
| `SetCurrentTier(NewTier: int)` | change le tier, diffuse `OnQuestChanged` |
| `OnQuestChanged` | dispatcher sans paramètre, diffusé aussi après un chargement réussi |
| Clés de sauvegarde | `Quest.IntroDone`, `Quest.Accepted`, `Quest.Tier` |
| Interne | `WriteToSave`, `ReadFromSave` (appelées par les délégués, ne pas appeler ailleurs) |

## Vérifications
PIE sur `Lvl_FirstPerson`, autosave arrêtée. Téléportation du joueur, visée et appels de sauvegarde faits par Python ; ouvertures par frappe simulée de E ; boutons pressés par `widget_click`.

| Cas | Résultat |
|---|---|
| Partie neuve, viser le mage, E | fenêtre ouverte sur la 1re ligne d'intro, « Suivant » (capture d'écran regardée) |
| « Suivant » jusqu'au bout | dernière ligne avec « Fermer » ; après fermeture : `bIntroDone` et `bQuestAccepted` vrais, tier 0, curseur masqué |
| Intro faite, E sur le mage | séquence `Rappel_T0` |
| État vrai / vrai / 2, `SaveToSlot` slot temporaire, remise à zéro, `LoadFromSlot` | vrai / vrai / 2 restaurés ; un seul mage |
| Second `LoadFromSlot` du même slot | même état, toujours un seul mage |
| `Manuel.sav` chargée en lecture seule (sans clés `Quest.*`) | chargement réussi, false / false / 0, un seul mage |
| Régression : après fermeture du dialogue, E sur une caisse au sol (Wood x100) | contenu transféré, caisse détruite (le jeu reçoit bien les touches) |
| Régression : E sur une forge (créée dans le PIE seulement) | interface de la machine ouverte |

Slot temporaire supprimé, Play arrêté, aucun acteur de test dans le niveau, aucun package non sauvegardé. `Manuel.sav` (3329 octets) et `Autosave_0.sav` (6086 octets) : même taille et même date de modification qu'au début.

Note pour les tests par script : en PIE, `set_editor_property` sur ce composant relance les construction scripts du personnage ; utiliser `PropertyAccessChangeNotifyMode.NEVER` ou les fonctions du composant.

## Limites
- Non testé : vrai clavier/souris (AZERTY), clic réel sur les boutons, menu pause, F9, « Reprendre », nouvelle partie depuis le menu principal, redémarrage du jeu, build packagé.
- Le dialogue ne se ferme que par « Fermer » à la dernière ligne (pas de saut ni d'Échap). Le jeu n'est pas mis en pause. Charger une partie pendant que la fenêtre est ouverte n'a pas été testé.
- La quête est acceptée automatiquement à la fin de l'intro (pas de choix).
- Un tier sans lignes `Rappel_T<n>` n'est pas géré (non testé, texte vide attendu).
- Aspect provisoire : mannequin Quinn, pas de barbe, pas d'invite « E », pas de rotation vers le joueur.

## Reste à faire
- Carnet d'objectifs : lire `BPC_Quest` et se lier à `OnQuestChanged`.
- Livraison et validation du tier 0 : vérifier et retirer les objets, puis `SetCurrentTier(1)` ; ajouter les lignes `Rappel_T1` avant.
- Remise du bâton par le mage et tutoriel des deux runes (GDD), hors de cette première version.
- Relire et remplacer les textes provisoires.
