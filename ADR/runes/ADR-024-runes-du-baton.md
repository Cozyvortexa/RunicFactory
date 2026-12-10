# ADR-024 — Runes du bâton (données et sélection)

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : runes du bâton (`ADR/runes/`)
- **Tâches roadmap** : M02, M05, C08
- **Complète** : ADR-017

## Contexte

`BP_Staff` n'avait aucune variable, seulement un événement `Use`. Le GDD définit sept runes avec un coût en mana (Récolte 10/s, Transfert d'énergie 25/s, Scan 30, Gain de vitesse 5/s, Téléportation 50, Manipulation à distance 10, Vol 20/s), équipées sur le bâton et choisies par une barre de runes.

## Décision

- Structure `/Game/Structure/Struct_Rune` : `RuneName` (name), `ManaCost` (float), `bContinuous` (bool), `Description` (text).
- DataTable `/Game/Structure/Storage/DT_Runes` avec les sept runes : Harvest, EnergyTransfer, Scan, SpeedBoost, Teleport, RemoteManipulation, Flight.
- `BP_Staff` : variables `EquippedRunes` (défaut Harvest, EnergyTransfer) et `ActiveRuneIndex` (0) ; fonctions `SelectRune(Index)`, `GetActiveRune() -> Name` et `SpendActiveRuneMana(Owner)` (lit le coût dans `DT_Runes` et appelle `TrySpend` du composant `Mana`).
- L'événement `Use` affiche le nom de la rune active.

## Dette assumée

- `SpendActiveRuneMana` n'est pas encore appelée par `Use`.
- Aucune rune n'est branchée sur une action de jeu (récolte, transfert).
- Les touches 1 à 9 et la molette pour changer de rune touchent `BP_FirstPersonCharacter` : tâche suivante.

## Conséquences

- Les coûts des runes sont modifiables dans la table sans toucher aux Blueprints.

## Réalisation

- `Struct_Rune` et `DT_Runes` créés, sept lignes importées sans erreur.
- `BP_Staff` : `EquippedRunes`, `ActiveRuneIndex`, `SelectRune`, `GetActiveRune`, `SpendActiveRuneMana(Owner) -> Success` ; compile sans erreur.
- `Use` : un `Print String` du nom de la rune active est inséré entre l'événement et le raycast d'interaction existant ; la seule liaison remplacée est `Use.then` vers le raycast, qui reste la suite du chemin. Le message s'affiche à chaque utilisation du bâton, ce qui est du bruit à retirer quand les runes seront branchées.
- Rien n'est testé en Play In Editor.
