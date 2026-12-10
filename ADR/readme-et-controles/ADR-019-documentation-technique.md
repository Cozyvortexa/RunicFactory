# ADR-019 — Mise à jour de la documentation technique

- **Statut** : implémenté
- **Date** : 2026-12-10
- **Fonctionnalité** : documentation et contrôles (`ADR/readme-et-controles/`)
- **Tâche roadmap** : C05 (suite de l'ADR-014)

## Contexte

`Documentation_technique.docx` ne décrivait que le premier prototype (ports, usines, rails). Depuis, le projet a gagné un inventaire C++, des belts sur grille, un mana et des DataTables.

## Décision

- Ajout d'une section « 7. Architecture actuelle » avant la partie 2 (déclaration sur l'IA), sans modifier les sections 1 à 6 ni les images : inventaire, belts et ItemManager, GridPlacer, ports, machines, mana, DataTables, index des ADR.
- Les points non confirmés sont marqués « à confirmer » : sort de BP_Rail face aux belts, liste de recettes par machine.
- Le texte s'appuie sur les en-têtes C++ et les ADR 001 à 017 ; rien n'a été relu dans les graphes Blueprint au-delà de l'audit.

## Conséquences

- La documentation reflète l'état du projet au 10 décembre 2026.
- Elle sera à relire quand le menu de construction, la jauge de mana et les recettes par machine existeront.
- `ADR-013` indique encore qu'`Item2` n'est pas supprimé ; la ligne l'a été depuis. À corriger.
