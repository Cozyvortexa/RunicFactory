# ADR-156 — Titre « Runic Factory » en lettres géantes (scène MainMenu)

Statut : En attente (aucune lettre placée)
Date : 2026-12-18
Fonctionnalité : Titre du menu principal
Tâches roadmap : Placer RUNIC et FACTORY dans la scène du menu
Complète : non

## Contexte
Niveau ouvert : /Game/MainMenu/MainMenu (8 acteurs : lumière directionnelle, SkyAtmosphere, SkyLight, brouillard, nuages, PlayerStart, SM_SkySphere, Landscape). Aucune caméra (CameraActor) dans le niveau. Le niveau avait déjà des modifications non sauvegardées avant mon intervention.
Lettres dans /Game/Asset/Title : SM_Title_Crystal_{R,U,N,I,C} (pour RUNIC) et SM_Title_Metal_{F,A,C,T,O,R,Y} (pour FACTORY), matériau MI_Title. Chaque maillage est déjà positionné dans un alignement commun (pivot au centre du mot, texte lisible le long de +X, épaisseur sur Y, haut = +Z). RUNIC : X de -207 à 209, Z de 121 à 249. FACTORY : X de -317 à 317, Z de -6 à 104. La face avant est probablement -Y (à confirmer visuellement).

## Décision
Ne rien placer. La vue de la capture de l'utilisateur ne correspond à aucune caméra lisible : le viewport a renvoyé deux transformations différentes (-1317,-621,508 / pitch -5 / yaw 11 puis 2584,-5608,2510 / pitch -31,6 / yaw 92), et un rendu depuis la première ne ressemble pas à la capture (la capture regarde les terrasses de plus haut et de plus près). Placer les mots sur les lignes rouge/violette aurait donc été une supposition.

## Réalisation
Inspection du niveau, des 12 maillages (bornes), tests de raycast sur le Landscape (sol à Z = 0 environ près de l'origine). Aucun acteur ajouté, aucune sauvegarde. Caméra du viewport restaurée à sa position d'origine.

## Limites
Rien n'est posé ; l'orientation de la face avant n'est pas vérifiée.

## Reste à faire
Se placer à la vue voulue dans le viewport (ou donner une caméra/PlayerStart de référence), puis relancer : un acteur Static Mesh par lettre, tous avec la même position, rotation (yaw face caméra) et échelle par mot, dans le dossier d'outliner « Title » ; mots réglables en déplaçant/échelonnant ensemble les acteurs du dossier Title. Ensuite Ctrl+S sur le niveau.
