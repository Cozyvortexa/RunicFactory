# ADR-110 — Le générateur choisit sa machine parmi celles qui ne sont pas pleines

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-16
- **Fonctionnalité** : générateur de fortune (`ADR/generateur-de-fortune/`)
- **Tâches roadmap** : M16, M13
- **Complète** : ADR-038, ADR-100

## Contexte
Test du 16/12 : le générateur affichait « En pause : machine pleine » alors que la fonderie voisine manquait de mana. Il se liait à la machine la plus proche trouvée à ce moment-là et la gardait tant qu'elle existait, même pleine. Aucune machine n'est placée dans `Lvl_FirstPerson` : la machine pleine venait probablement d'une sauvegarde faite avant le départ à 0 mana (ADR-106).

## Décision
Décision du développeur (2026-12-16) : une seule cible fixe, comme le GDD et ADR-100, mais choisie **parmi les machines qui ne sont pas pleines** (`ManaStorage < MaxManaStorage`) dans `TargetSearchRadius`, la plus proche d'abord. Pas de changement de cible ensuite, sauf si elle est détruite.

## Réalisation
- `BP_FortuneGenerator.FindTargetMachine` : `GetAllActorsOfClass(BP_BaseFactory)` puis `ForEachLoop` qui garde la plus proche dont le mana n'est pas plein et dont la distance est inférieure à la meilleure trouvée (initialisée au rayon). Variables `BestTemp`, `BestDistTemp`. Si une machine est trouvée, `TargetMachine` la reçoit. Compilé et sauvegardé.
- L'ancien `FindNearestActor` et son cast sont supprimés.

## Limites
- Tant qu'aucune machine non pleine n'est à portée, le texte affiche « Aucune machine à portée ».
- L'aperçu de pose d'une machine (0 mana) peut être choisi un instant ; il disparaît à la pose ou à l'annulation et le générateur se relie alors.
- Une machine déjà liée qui se remplit reste la cible (ADR-100) : le générateur attend qu'elle consomme.
- Les anciennes sauvegardes gardent leurs machines à 100 mana.

## Reste à faire
- Test : poser un générateur près d'une machine pleine et d'une machine vide, vérifier la liaison à la vide.
- Indiquer au joueur quelle machine est liée.
