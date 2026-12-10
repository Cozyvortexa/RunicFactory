# ADR-029 — Effet de la rune Transfert d'énergie

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : runes (`ADR/runes/`)
- **Tâches roadmap** : M05
- **Complète** : ADR-017, ADR-023, ADR-024

## Contexte

Le GDD fixe la rune Transfert d'énergie à 25 mana/s, sans perte, du joueur vers une machine. Les machines ont désormais une réserve (`ManaStorage`, `ReceiveMana`, ADR-023) et le joueur un composant `BPC_Mana` (`TrySpend`, ADR-017).
`BP_Staff.Use` fait un raycast vers l'objet visé : si celui-ci implémente l'interface d'interaction, l'événement `Interact` est envoyé, sinon rien ne se passe. On ne sait pas à quelle fréquence `Use` est appelé tant que le bouton est maintenu.

## Décision

- `BP_Staff` reçoit la fonction `TransferToMachine(Owner, Target)`, appelée depuis `Use` après le raycast, sur les deux issues du test d'interaction (la machine peut être interactive ou non).
- Elle n'agit que si la rune active est `EnergyTransfer` et si `Target` est un `BP_BaseFactory`.
- Le débit est limité par un intervalle : `TransferInterval` (0,2 s) et `TransferChunk` (5 mana), soit 25 mana/s au maximum, quelle que soit la fréquence d'appel de `Use`. `LastTransferTime` mémorise le dernier transfert.
- Chaque transfert retire `TransferChunk` du joueur par `TrySpend`, puis ajoute la même quantité à la machine par `ReceiveMana` : aucune perte.

## Conséquences

- Les machines peuvent être rechargées à la main ; `bRequiresMana` pourra être activé sur les machines.
- Le coût de la rune dans `DT_Runes` (25) est un débit par seconde : `TransferChunk` doit rester cohérent avec lui (coût × intervalle).
- Non testé en jeu : la fréquence réelle d'appel de `Use` et le comportement quand le joueur lâche le bouton.

## Réalisation

- `BP_Staff` : variables `TransferInterval` (0,2), `TransferChunk` (5), `LastTransferTime`, fonction `TransferToMachine(Owner, Target)`. Elle compile.
- Elle est appelée depuis `Use` sur les deux issues du test d'interaction, sans toucher aux liens existants.
- Le Print String de debug de la rune active est toujours dans `Use` : à retirer après test.
- `bRequiresMana` reste à false sur les machines tant que le transfert n'est pas validé en jeu.
