# ADR-100 — Générateur de fortune : pas de bois brûlé quand la machine est pleine

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-13
- **Fonctionnalité** : générateur de fortune (`ADR/generateur-de-fortune/`)
- **Tâches roadmap** : M16
- **Corrige** : ADR-038 (point 4)

## Contexte
`BP_FortuneGenerator` continuait de brûler du bois quand sa cible était pleine (ADR-038) : `ReceiveMana` de `BP_BaseFactory` borne `ManaStorage` entre 0 et `MaxManaStorage`, le mana en trop était donc perdu. La roadmap (M16) demandait de « changer de cible quand la machine est pleine », alors que le GDD dit que le générateur « se lie à une seule machine ».

## Décision
- Quand `TargetMachine.ManaStorage >= TargetMachine.MaxManaStorage`, le générateur ne fait rien : ni bûche consommée, ni décompte de `BurnTimeLeft`, ni envoi de mana.
- Une seule machine liée, conformément au GDD : **pas de bascule vers une autre cible**.
- Décision du développeur (2026-12-13) : la demande de changement de cible est abandonnée, la logique du GDD fait foi.

## Réalisation
- `/Game/Blueprint/Factory/BP_FortuneGenerator`, EventGraph : après le `Branch(IsValid(TargetMachine))` du Tick, nouveau `Branch(ManaStorage >= MaxManaStorage)` ; vrai : rien ; faux : chaîne de combustion existante, inchangée.
- Compilé (0 erreur, 0 avertissement) et sauvegardé. Aucun autre asset modifié, aucun C++.
- Avant la modification, l'asset différait de son fichier par une seule valeur de pin normalisée par l'éditeur (`0` → `0.0`, sans effet) ; elle est partie avec la sauvegarde.

## Conséquences
- Une bûche entamée est mise en pause, puis reprend dès que la machine a consommé du mana.
- La reprise se fait au moindre point de mana manquant : au plus le mana d'un tick est perdu par la borne.
- Le chargement du bois (`LoadWoodFrom`) et la sauvegarde sont inchangés.

## Reste à faire
- Test en jeu : charger du bois près d'une machine pleine (le stock de bois ne doit pas baisser), puis laisser la machine consommer (la combustion reprend).
- M16 reste ouverte pour le coût en cristaux, le mesh et le retour visuel.
