# ADR-085 — Demande réelle des machines et valeurs de transfert affichées

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-11
- **Fonctionnalité** : réseau de mana (`ADR/mana-machines/`)
- **Tâches roadmap** : M15, M17
- **Complète** : ADR-081, ADR-082

## Contexte
Premier test du réseau (ADR-082) : la fonderie « arrête de produire » et le développeur ne sait pas s'il existe des valeurs de transfert. Le réseau livre `demande × 0,2 s` à chaque évaluation, avec `demande = ManaDemandPerSecond` (20, fixe, ADR-081).

## Cause
Chaque craft coûte `EnergyCostPerCraft` (10) quelle que soit sa durée. Le besoin réel est donc `EnergyCostPerCraft / durée de l'action` :

| Machine | Durée de l'action | Consommation réelle | Livré avant (20/s) |
|---|---|---|---|
| Four, recette Raffinage | 0,2 s | 50 mana/s | insuffisant |
| Extracteur | 1 s (`ExtractionIntervalSeconds`) | 10 mana/s | suffisant |
| Forge, scierie | 2 s (valeur communiquée, non relue) | 5 mana/s | suffisant |

Une recette rapide vide la réserve (100) puis tourne au rythme de la livraison, soit 40 % de sa cadence. Aucune valeur de transfert n'était affichée.

## Décision
- Nouvelle fonction `BP_BaseFactory.GetActionDurationSeconds` (sortie `Duration`) : `SafeDivide(BaseCraftTime, Speed)`, soit la durée utilisée par le timer de `TryStartCraft`. Surchargée dans `BP_Extractor` : renvoie `ExtractionIntervalSeconds`.
- `GetManaDemandPerSecond` (interface `ManaConsumer`) : si `bRequiresMana` et `ManaStorage < MaxManaStorage`, renvoie `min(max(ManaDemandPerSecond, EnergyCostPerCraft / durée), MaxManaStorage × 5)`, sinon 0. Durée ≤ 0 (par exemple `BaseCraftTime` = 0 tant qu'aucune recette n'est choisie) : `SafeDivide` renvoie 0 et le `max` donne `ManaDemandPerSecond`. Le plafond `MaxManaStorage × 5` correspond à un stock plein par évaluation de 0,2 s ; `ReceiveMana` plafonne de toute façon.
- Affichage dans `WBP_IO_Factory` et `WBP_Extractor` : un texte `NetText` créé à l'exécution, rafraîchi par le timer de 0,2 s existant (nouvel événement `UpdateNetText` appelé en tête de `UpdateManaGauge`) :
  - `Réseau : +N mana/s` (vert, `GetSupplyRate` arrondi à l'entier) si `GetPylonOf` est valide et l'apport est supérieur à 0 ;
  - `Réseau : raccordée, en attente` (gris) si pylône valide et apport 0 ;
  - `Réseau : non raccordée` (gris) sinon ;
  - ligne suivante `Consommation : X.X mana/s` (`EnergyCostPerCraft / durée`, 1 décimale, 0.0 si durée ≤ 0).

## Réalisation
- `BP_BaseFactory` : fonction `GetActionDurationSeconds`, graphe `GetManaDemandPerSecond` réécrit (l'appel de durée est dans la chaîne exec, une fonction non pure hors chaîne est élaguée). `BP_Extractor` : surcharge de `GetActionDurationSeconds`.
- `WBP_IO_Factory` : variables `NetText`, `NetLine` ; `NetText` ajouté à l'Overlay de la jauge (aligné en bas, centré) à la fin de `StartManaGauge`, avant le `Set Content` sur `PowerStorage`.
- `WBP_Extractor` : mêmes variables ; `NetText` ajouté à `Content_VBox` sous la jauge (après `Add Child to Vertical Box`, chaîne vers `Clear Timer` rétablie).
- Dossier `/Game/Blueprint/Factory` recompilé (7 Blueprints, 0 erreur, 0 avertissement) : `BP_BaseFactory`, `BP_IO_Factory`, `BP_Extractor`, `BP_Furnace`, `BP_Forge`, `BP_Sawmill` compilés ; widgets compilés et sauvegardés.
- Vérification du point 3 (aucune modification) : `ReceiveMana` de `BP_IO_Factory` plafonne puis rappelle `TryStartCraft` sans condition, mais `TryStartCraft` commence par un test sur l'état de la machine et ne relance que depuis l'état inactif ; pas de défaut clair. Le craft échoue proprement (`ConsumeMana` faux) si le stock est insuffisant et repart au prochain apport. L'état bloqué (ADR-068) n'a pas été lu en détail.

## Reste à faire
- Test en jeu : fonderie en Raffinage sur un réseau à 300 mana/s ; la ligne doit afficher `Consommation : 50.0 mana/s` et `Réseau : +50 mana/s`. Vérifier le rendu : texte en bas de la jauge (`WBP_IO_Factory`), sous la jauge (`WBP_Extractor`) ; `Mana insuffisant`, barre de craft et glisser-déposer inchangés.
- Une consommation de 50 mana/s par four est élevée face à un générateur de 300 : le réseau saute dès 6 fours en Raffinage. À équilibrer (coût par craft ou durée).
- Relire les durées de forge et scierie (2 s communiquées, non relues) et l'état bloqué ADR-068.
