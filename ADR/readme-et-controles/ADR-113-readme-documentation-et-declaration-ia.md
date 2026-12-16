# ADR-113 — README, documentation technique et déclaration sur l'IA mis à jour

- **Statut** : implémenté
- **Date** : 2026-12-16
- **Fonctionnalité** : readme-et-controles
- **Tâches roadmap** : M27
- **Complète** : ADR-014, ADR-019

## Contexte
Le README disait que la sauvegarde, les runes, le mana du joueur et le réseau de pylônes n'existaient pas, et ses contrôles étaient ceux du 10 décembre. La documentation technique s'arrêtait à cette date. La déclaration sur l'IA décrivait seulement une aide ponctuelle au débogage, alors que l'IA modifie maintenant directement les assets du projet.

## Décision
- `README.md` réécrit : état actuel, contrôles réels (dont F1 et le menu pause), F5/F9 retirées, cible GDD réduite à P (statistiques), liens vers les ADR et la documentation.
- `Documentation_technique.docx`, partie 1 : section 7 corrigée (pose, coût, machines, mana du joueur, DataTables), sections 7.8 à 7.13 ajoutées (construction, réseau de mana, générateur de fortune, sauvegarde, minimap, menu pause et contrôles), index des ADR complété (7.14).
- Partie 2 (déclaration) : usage actuel décrit (agent relié à l'éditeur, ADR, roadmap, README), rôle du développeur (décisions, tests en jeu), nouvelles limites (pas de test en jeu par l'IA, modifications directes).

## Limites
- Le texte de la déclaration est écrit à la première personne au nom de l'auteur : il doit être relu et corrigé par lui.
- Les nombres de lignes des DataTables ne sont pas revérifiés : la section renvoie à la table du projet.
- Les sections 1 à 6 (prototype ports et rails) sont inchangées.

## Reste à faire
- Relecture de l'auteur, surtout la partie 2.
- Remettre à jour la section 7 à chaque nouvelle fonctionnalité.
