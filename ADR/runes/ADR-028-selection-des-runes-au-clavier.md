# ADR-028 — Sélection des runes au clavier (touches 1 à 9)

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : runes (`ADR/runes/`)
- **Tâches roadmap** : M02
- **Complète** : ADR-024

## Contexte

`BP_Staff` sait choisir une rune active (`SelectRune(Index)`), mais rien ne l'appelle. Le GDD prévoit une barre de runes sélectionnée par les touches 1 à 9 et la molette.
La molette sélectionne aujourd'hui les items de la hotbar (`SwitchFocusItem`) ; la barre de runes la remplacera plus tard.

## Décision

- L'outil de configuration des entrées ne permet pas de régler la valeur d'un modificateur Scalar : une seule action Axis1D mappée sur neuf touches n'est donc pas réalisable. On crée neuf actions numériques `IA_Rune1` à `IA_Rune9` dans `/Game/Input/Actions`.
- Chacune est mappée dans `IMC_Default` sur la touche One à Nine, avec un déclencheur Pressed.
- Dans `BP_FirstPersonCharacter`, une fonction `SelectRuneByIndex(Index)` lit `ObjectInHand`, le convertit en `BP_Staff` et appelle `SelectRune(Index)`. Neuf événements d'entrée appellent cette fonction avec l'index 0 à 8.
- Seuls des nœuds sont ajoutés : aucun nœud existant du graphe du personnage n'est modifié.

## Conséquences

- Les touches 1 à 9 choisissent la rune active du bâton tenu ; elles ne font rien si on tient autre chose.
- Les touches 1 à 9 ne sont pas utilisées par la hotbar actuelle (molette uniquement). À revérifier si un jour la hotbar change.
- Le profil AZERTY ne change rien : on utilise les touches de la rangée haute par code (One à Nine). Les chiffres sont accessibles avec Maj sur un AZERTY ; l'ergonomie est à revoir (tâche M01, profils de clavier).

## Réalisation

- Les touches 1 à 9 n'étaient pas utilisées dans `IMC_Default`. La démolition est sur F (et non X comme dans le GDD) : écart à trancher.
- Le Blueprint du personnage compile. Les neuf événements ont été placés sans soin de mise en page dans l'éditeur.
- Non vérifié : que `ObjectInHand` contienne bien le `BP_Staff` quand le joueur tient le bâton ; sinon les touches ne font rien.
