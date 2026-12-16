# ADR-115 — Garde-fou contre une fabrication bloquée (fonderie)

- Statut : Acceptée (à confirmer en jeu)
- Date : 2026-12-16
- Fonctionnalité : machines de transformation (BP_IO_Factory et dérivés)
- Tâches roadmap : correctif
- Complète : ADR machines-par-recette

## Contexte
Le joueur signale que la fonderie ne produit plus de lingots : le minerai s'empile dans l'entrée, la mana est pleine (100/100) et le réseau est correct. La lecture en direct de la machine pendant un Play a montré : MachineState = NewEnumerator1 (fabrication en cours), entrée pleine, sortie vide, LastUpdateTime figé. La machine croyait fabriquer mais le minuteur n'existait plus.

Dans `BP_IO_Factory.TryStartCraft`, l'état NewEnumerator1 n'était relié à rien : tant que la machine restait dans cet état, plus aucun appel (arrivée de minerai, réception de mana) ne pouvait relancer une fabrication.

## Décision
Quand TryStartCraft est appelée en état NewEnumerator1, la machine vérifie si son minuteur (TimerHandle) est actif. S'il est actif, rien ne change. S'il ne l'est pas, la machine reprend le chemin normal (même branche que l'état libre) et relance la fabrication.

## Réalisation
- Nœuds ajoutés dans `TryStartCraft` : Get TimerHandle → Is Timer Active by Handle → Branch ; `else` relié à la branche de contrôle de recette.
- Blueprint compilé et sauvegardé.
- Vérifié en éditeur : une fonderie remise à l'état libre se remet à produire (plus de 48 lingots en 40 s, avec réapprovisionnement par belt). La logique de base (recettes, mana, remise à l'état libre) fonctionne.

## Limites
- La cause exacte de la perte du minuteur n'est pas identifiée ; le garde-fou la corrige sans l'expliquer.
- Le cas n'a pas pu être reproduit sur une scène neuve (le réseau de mana n'y est pas alimenté). Test à refaire en jeu.

## Reste à faire
- Confirmer en jeu et dans un build empaqueté.
- Chercher l'origine de la perte du minuteur si le problème revient.
