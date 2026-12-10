# ADR-017 — Mana du joueur (composant BPC_Mana)

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : mana (`ADR/mana/`)
- **Tâches roadmap** : M03 (mana du joueur), base de M05, M15 et C03

## Contexte

Le projet n'a aucune notion de mana côté joueur. Seul `BP_BaseFactory` porte `EnergyCostPerCraft` (10), non consommé par l'extracteur.
Le GDD fixe : 100 de mana de base, régénération de 30/s après 1 s sans dépense, coûts par rune (Récolte 10/s, Transfert 25/s, Scan 30/usage, etc.).

## Décision

Créer un composant Blueprint `BPC_Mana` (`/Game/Blueprint/Mana/BPC_Mana`), ajouté à `BP_FirstPersonCharacter`.

Variables :
- `MaxMana` (défaut 100), `CurrentMana`, `RegenPerSecond` (30), `RegenDelay` (1.0 s), `TimeSinceLastSpend`.

Fonctions :
- `TrySpend(Amount) -> bool` : retire le mana si disponible, remet `TimeSinceLastSpend` à 0.
- `AddMana(Amount)` : borne à `MaxMana`.
- Événement Tick : une fois `RegenDelay` écoulé, `CurrentMana += RegenPerSecond * DeltaTime`.
- Événement `OnManaChanged` pour la future jauge du HUD.

Le composant ne connaît ni runes ni machines : ceux-ci appelleront `TrySpend`.

## Conséquences

- Les bonus d'équipement (+50/+100/+200 % de réserve) agiront sur `MaxMana`.
- Reste à faire : jauge HUD, coûts des runes, passage des machines au mana par seconde (C03).

## Réalisation

- `/Game/Blueprint/Mana/BPC_Mana` créé : variables `MaxMana` (100), `CurrentMana` (100), `RegenPerSecond` (30), `RegenDelay` (1.0), `TimeSinceLastSpend`.
- Fonctions `TrySpend(Amount) -> Success` et `AddMana(Amount)` (bornée entre 0 et `MaxMana`), dispatcher `OnManaChanged(CurrentMana)`.
- Événement `ReceiveTick` : incrémente `TimeSinceLastSpend`, puis régénère `RegenPerSecond * DeltaSeconds` une fois `RegenDelay` écoulé et tant que le mana est sous `MaxMana`.
- Composant `Mana` ajouté à `BP_FirstPersonCharacter` ; les deux Blueprints compilent sans erreur.
- Non vérifié en Play In Editor : le comportement de la régénération reste à tester.
