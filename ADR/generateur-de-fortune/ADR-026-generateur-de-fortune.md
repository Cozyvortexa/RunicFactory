# ADR-026 — Générateur de fortune

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : générateur de fortune (`ADR/generateur-de-fortune/`)
- **Tâche roadmap** : M16
- **Complète** : ADR-023

## Contexte

Au tier 1, les machines ont leur propre réserve de mana (`ManaStorage`, ADR-023). Le GDD prévoit un « générateur de fortune » : il brûle du bois chargé à la main, produit 10 mana/s et alimente une seule machine.
`BP_BaseFactory` expose déjà `ReceiveMana(Amount)`, mais rien ne l'appelle encore.

## Décision

Créer `/Game/Blueprint/Factory/BP_FortuneGenerator` (Actor, cube provisoire).

Variables :
- `FuelWood` (int, 0) et `MaxFuelWood` (int, 10), éditables.
- `ManaPerSecond` (10), `SecondsPerWood` (10), `BurnTimeLeft` (0).
- `TargetMachine` (`BP_BaseFactory`, éditable sur l'instance) : une seule machine par générateur.

Fonction `AddFuel(Amount) -> Accepted` : ajoute du bois jusqu'à `MaxFuelWood` et renvoie la quantité acceptée.

`ReceiveTick` :
- Si `BurnTimeLeft <= 0` et `FuelWood > 0` : retire 1 bois et remet `BurnTimeLeft` à `SecondsPerWood`.
- Tant que `BurnTimeLeft > 0` : le diminue de `DeltaSeconds` et appelle `ReceiveMana(ManaPerSecond * DeltaSeconds)` sur `TargetMachine` si elle est valide.

## Conséquences

- 1 bois donne 100 mana (10 mana/s pendant 10 s).
- Dette : chargement du bois par le joueur (interaction), ajout à `DT_Items` comme bâtiment, coût en cristaux de la Vallée (GDD), activation de `bRequiresMana` sur les machines, remplacement du cube provisoire.

## Réalisation

- `/Game/Blueprint/Factory/BP_FortuneGenerator` créé avec un cube provisoire (`Body`), les variables prévues, `AddFuel` et la logique de `ReceiveTick`. Il compile sans erreur.
- `BP_BaseFactory` n'est pas modifié ; le générateur appelle son `ReceiveMana`.
- Rien n'est posé dans le niveau, rien n'est testé en jeu.
