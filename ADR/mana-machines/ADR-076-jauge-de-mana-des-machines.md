# ADR-076 — Jauge de mana des machines (WBP_IO_Factory, WBP_Extractor)

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-11
- **Fonctionnalité** : mana des machines (`ADR/mana-machines/`)
- **Tâches roadmap** : M15
- **Complète** : ADR-069, ADR-075

## Contexte
L'ADR-075 impose du mana à toutes les machines (`BP_BaseFactory` : `ManaStorage`, `MaxManaStorage`, `bRequiresMana` vrai par défaut), mais le joueur ne voyait ni la réserve ni la cause d'un arrêt par manque de mana. Il fallait une jauge dans l'interface des machines à craft (`WBP_IO_Factory`) et dans celle de l'extracteur (`WBP_Extractor`).

Contraintes déjà connues : on ne peut pas ajouter de widget dans un NamedSlot hérité ni envelopper des widgets existants dans l'éditeur. On applique donc le contournement de l'ADR-069 : les widgets sont créés à l'exécution (Construct Object from Class : Overlay, ProgressBar, 2 TextBlock) la première fois, puis ajoutés à une zone du parent. Les références machine étant posées après `Construct` (ADR-050), le démarrage est branché sur la fin du chemin d'ouverture et non sur `Construct`.

## Décision
- Une jauge de mana par interface : ProgressBar bleue (R0.1 G0.4 B1.0) + texte « 42 / 100 » (valeurs arrondies à l'entier) dans un Overlay créé à l'exécution.
- Percent = `SafeDivide(ManaStorage, MaxManaStorage)` (division sûre, 0 si le max est 0).
- Rafraîchissement par un timer en boucle de 0,2 s (`ManaTimer`), démarré à l'ouverture, arrêté à la fermeture/destruction ; `IsValid` sur la machine (et sur la barre) à chaque mise à jour.
- Si `bRequiresMana` est faux : l'Overlay est Collapsed. Sinon il est SelfHitTestInvisible (pas d'impact sur les clics ni le glisser-déposer).
- Si `ManaStorage <= 0` et `bRequiresMana` : le compteur est masqué et un texte rouge « Manque de mana » (`ManaLowText`) est affiché à sa place.
- Emplacement : `WBP_IO_Factory` utilise le NamedSlot hérité libre `PowerStorage` (de `WBP_BaseFactoryWidget`, position 100,676, 203x190), distinct de `FactoryState` (barre de progression ADR-069) et des slots d'entrée/sortie : aucun chevauchement. `WBP_Extractor` ajoute l'Overlay à la fin de `Content_VBox`.

## Réalisation
Aucun C++. Chaque widget a été compilé (sans erreur ni avertissement) et sauvegardé.

**WBP_IO_Factory** (`/Game/Widgets/Factory/`)
- Variables (catégorie `ManaGauge`) : `ManaRoot` (Overlay), `ManaBar`, `ManaText`, `ManaLowText`, `ManaTimer` (TimerHandle).
- Événements personnalisés : `StartManaGauge`, `UpdateManaGauge`, `StopManaGauge`.
- Branchement : `StartManaGauge` est appelé à la suite de `UpdateCraftProgress` à la fin de `StartCraftProgress` (lui-même lancé à la fin de `DisplayWidget`) ; `StopManaGauge` est appelé à la suite de `Clear Timer` de `StopCraftProgress` (appelé par Exit Cleanup / Destruct). Les chaînes existantes de l'ADR-069 ne sont pas modifiées, seules leurs sorties exec vides sont prolongées.
- `StartManaGauge` : si `ManaBar` est valide, simple redémarrage du timer ; sinon création de l'Overlay, de la barre et des deux textes (alignements centrés, barre bleue, texte rouge, « Manque de mana »), `Set Content` sur `PowerStorage`, puis `Clear and Invalidate Timer` → `Set Timer by Event` (0,2 s, boucle) → `UpdateManaGauge`.

**WBP_Extractor** (`/Game/Widgets/Factory/`)
- Mêmes variables et événements ; `StartManaGauge` appelé à la suite de `Set Timer by Function Name` (RefreshStorage) dans `Construct`, `StopManaGauge` à la suite de `Clear Timer by Function Name` dans `Destruct`. La machine lue est `ExtractorRef`.
- L'Overlay est ajouté par `AddChildToVerticalBox` sur `Content_VBox` (donc sous le bouton « Fermer »).

## Conséquences / limites
- Non testé en jeu (PIE non lancé) : à valider visuellement (taille de la barre dans l'Overlay, lisibilité du texte, position de la jauge de `WBP_IO_Factory` en bas à gauche, position sous « Fermer » pour l'extracteur).
- Le slot `PowerStorage` est réservé de fait à la jauge de mana ; s'il est utilisé plus tard pour l'énergie, prévoir un autre emplacement.
- Les variables `ManaStorage` / `MaxManaStorage` / `bRequiresMana` sont lues via `BP_BaseFactory` ; `BP_Staff` et `BP_Extractor` (modifiés par ailleurs) n'ont pas été touchés.

## Test
1. Ouvrir une machine à craft : la jauge bleue et « 100 / 100 » apparaissent, la barre de craft orange reste fonctionnelle.
2. Faire baisser `ManaStorage` : la barre et le compteur suivent (≈0,2 s) ; à 0, texte rouge « Manque de mana ».
3. Mettre `bRequiresMana` à faux : jauge masquée.
4. Même vérification avec l'extracteur ; fermer/rouvrir plusieurs fois (un seul timer actif) ; glisser-déposer inchangé.
