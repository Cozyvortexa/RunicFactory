# ADR-030 — Chargement du bois dans le générateur de fortune

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : générateur de fortune (`ADR/generateur-de-fortune/`)
- **Tâches roadmap** : M16
- **Complète** : ADR-026

## Contexte

`BP_FortuneGenerator` brûle du bois (`FuelWood`, max 10) mais rien ne permet au joueur d'en mettre. `AddFuel(Amount)` renvoie la quantité réellement acceptée. Les interactions (touche E) passent par l'interface `BPI_InteractableObject` (`Interact(Player)`). `UInventoryComponent` n'a pas de retrait par nom d'item : seulement `GetInventorySlots`, `GetItemAt` et `RemoveItemAt(index, amount)`.

## Décision

- `BP_FortuneGenerator` implémente `BPI_InteractableObject`.
- `Interact(Player)` appelle une fonction `LoadWoodFrom(Player)` : on parcourt les slots de `Player.Inventory`, on prend le premier slot d'item `Wood` non vide, on appelle `AddFuel(nombre du slot)`, puis `RemoveItemAt(slot, quantité acceptée)`. Un seul slot par interaction.
- Le bois en trop reste dans l'inventaire du joueur.
- Pas de nouveau C++.

## Conséquences

- Le joueur recharge le générateur en le visant avec E (ou avec le bâton, qui envoie aussi `Interact`).
- Un second tas de bois demande une seconde interaction : acceptable à ce stade.
- Aucun retour visuel (message, son) : à ajouter avec l'interface.

## Réalisation

- `BP_FortuneGenerator` implémente `BPI_InteractableObject`. L'événement `Interact` appelle `LoadWoodFrom(Player)`.
- `LoadWoodFrom` utilise un ForEachLoopWithBreak sur `GetInventorySlots` de `Player.Inventory`. Au premier slot non vide dont l'`ItemName` est `Wood`, il appelle `AddFuel(number)` puis `RemoveItemAt(index, quantité acceptée)` et sort de la boucle.
- Compile sans erreur. Non testé en jeu : le générateur n'est pas encore posé dans le niveau, et `TargetMachine` reste à renseigner à la main.
- Reste : retour visuel, mesh définitif, coût en cristaux, et choix de la machine cible sans réglage manuel.
