# ADR-138 — Suivi de quête à l'écran, désactivable depuis le carnet

- **Statut** : implémenté (première version), testé en PIE avec J simulée et `widget_click` ; à confirmer clavier/souris en main
- **Date** : 2026-12-17
- **Fonctionnalité** : narration (`ADR/narration/`)
- **Tâches roadmap** : non rattachée (demande directe)
- **Complète** : ADR-134 (carnet), ADR-136 (`GetCurrentStep`), ADR-137 (étape `CraftFirstRune`)

## Contexte
Le joueur doit voir en permanence l'étape de quête en cours, en haut à droite, et pouvoir masquer ce suivi depuis le menu de quête (carnet d'ingénieur, J).

## Décision
- Un widget non interactif (`HitTestInvisible`), ancré en haut à droite, ajouté au viewport avec un Z-order de -10 (sous les fenêtres existantes).
- Aucune logique d'étape dupliquée : lecture de `BPC_Quest.GetCurrentStep` à la création du widget et à chaque `OnQuestChanged`.
- Le widget est créé par `BPC_Quest` au `BeginPlay`. Le menu principal est une autre map (`/Game/MainMenu/MainMenu`) avec son propre personnage : le suivi n'y est pas créé.
- Réglage `bTrackerEnabled` (défaut : vrai) stocké dans `BPC_Quest` et sauvegardé par son mécanisme existant, clé `Quest.TrackerEnabled`. Clé absente = activé. Le réglage est donc **par sauvegarde**.

## Réalisation
Blueprints uniquement. Aucun C++, aucune modification de niveau ni de DataTable.

- Créé : `/Game/Blueprint/Quest/WBP_QuestTracker` (titre, objectif ; en `Tier0Delivery` / `Tier1Delivery`, une ligne `Nom livré / requis` par ligne de `DT_TierObjectives` du tier courant). Étape `None` : « Quête » / « Va parler au vieux mage ». Étape `Finished` : textes existants (« À suivre » / « Aucun objectif pour le moment. »).
- Modifié : `BPC_Quest` : variable `bTrackerEnabled`, fonction sans paramètre `ToggleTracker` (inverse le réglage et diffuse `OnQuestChanged`), une clé ajoutée en fin de `WriteToSave`, sa lecture dans `ReadFromSave` avant la diffusion existante, création du widget en fin de chaîne `BeginPlay`.
- Modifié : `WBP_EngineerNotebook` : bouton `BtnSuivi` au-dessus de « Fermer » (« Suivi de quête : activé / désactivé ») et fonction `MajSuivi`.

## Vérifications
PIE sur `Lvl_FirstPerson`, autosave arrêtée. États de quête posés par Python (drapeaux, `AddDelivered`, `SetCurrentTier`) ; le dialogue du mage et la table de craft n'ont pas été rejoués.

| Cas | Comment | Résultat |
|---|---|---|
| Début de partie | capture regardée | « Une rencontre » / « Va parler au vieux mage (E). », en haut à droite |
| Étape tier 0 + livraison, widget déjà affiché | drapeaux puis `AddDelivered(Stone, 37)`, capture regardée | mise à jour sans réouverture : « Faire ses preuves », Pierre 37 / 95, Planches 0 / 60, Minerai de fer 0 / 40 |
| Étape tier 1 | `SetCurrentTier(1)`, capture regardée | « Le deuxième palier », 0 / 600, 0 / 400, 0 / 300 |
| Terminé | `SetCurrentTier(2)`, capture regardée | « À suivre » / « Aucun objectif pour le moment. » |
| Carnet ouvert | J simulée, capture regardée | bouton « Suivi de quête : activé », carnet et suivi ne se chevauchent pas |
| Désactiver | `widget_click` sur `BtnSuivi`, capture regardée | suivi masqué, libellé « désactivé » |
| Réactiver | `widget_click` sur `BtnSuivi` puis `BtnFermer`, capture regardée | suivi de nouveau affiché |
| Persistance | slot temporaire sauvé suivi coupé, suivi réactivé, puis chargement du slot | suivi masqué après chargement, `bTrackerEnabled` = faux |
| Ancienne sauvegarde | `Manuel.sav` chargée en lecture seule, juste après le cas précédent | clé absente, `bTrackerEnabled` = vrai |

Slot temporaire supprimé, Play arrêté. `Manuel.sav` (3329 octets) et `Autosave_0.sav` (6086 octets) : même taille et même date de modification qu'au début.

## Limites
- Non testé : vrai clavier/souris, redémarrage du jeu ou de l'éditeur, passage réel par le menu principal (l'absence du suivi y est déduite de la map et du personnage distincts), menu Charger / F9, build packagé, autres résolutions.
- Non testé : la branche de repli « Va parler au vieux mage » pour une étape `None` (en partie normale l'étape de départ est `TalkToMage`) ; l'étape `CraftFirstRune` et `ReceiveStaff` n'ont pas été capturées (même chemin d'affichage).
- Non testé : superposition avec chaque fenêtre existante (inventaire, construction, machines, pause). Seul le carnet a été regardé ouvert.
- Le suivi reste affiché quand une fenêtre est ouverte (dessiné dessous).
- Un changement d'étape qui ne diffuse pas `OnQuestChanged` ne rafraîchirait le suivi qu'à la diffusion suivante.
- Le réglage est par sauvegarde, pas global au jeu.

## Reste à faire
- Test manuel clavier/souris, dont une partie enchaînant mage, bâton, première rune et livraison.
- Vérifier `T0_Stone` : `DT_TierObjectives` contient `Required` = 95 alors que l'ADR-134 (valeurs GDD) indique 100. Constaté, non modifié.
