# Runic Factory

Jeu de factory/automatisation en vue à la première personne, dans un univers steampunk semi-magique, développé sous Unreal Engine pour PC (Steam). Le joueur est un ingénieur magicien qui construit des lignes de production alimentées en mana. L'objectif final est de construire et de lancer un satellite depuis un canon orbital.

## État actuel du projet

Prototype en cours (mise à jour du 16 décembre 2026). Déjà présent :

- Personnage à la première personne (déplacement, visée, saut), inventaire et coffres avec glisser-déposer.
- Bâton à runes : récolte, transfert vers une machine, sélection de la rune à la molette ou avec les touches 1 à 9.
- Mana du joueur avec jauge à l'écran.
- Menu de construction (touche B), pose sur grille payée en ressources, démolition avec remboursement.
- Belts (tuyaux) posés en L, avec connexion entre belts.
- Machines : extracteur (posé sur un gisement), fonderie, forge, scierie, stockage. Chaque machine a sa réserve de mana et démarre à 0.
- Réseau de mana : pylônes avec portées et liens, générateur de fortune alimenté en bois.
- Minimap en haut à gauche.
- Sauvegarde et chargement par le menu pause.
- Menu principal (Start, Reprendre qui recharge la dernière sauvegarde et est grisé sans sauvegarde, Option, Quit) et menu pause (touche F1) avec un panneau « Comment jouer ».

Pas encore implémenté : contenu du menu d'options, tiers et objectifs de livraison, runes de vol et de téléportation, équipement. La feuille de route détaille la suite ; certains éléments (contenu du générateur de fortune, hotbar) ne sont pas encore sauvegardés.

## Contrôles actuels (clavier AZERTY)

| Touche | Action |
| --- | --- |
| **ZQSD** ou **flèches** | Se déplacer |
| **Souris** | Regarder |
| **Espace** | Sauter |
| **Clic gauche** | Utiliser le bâton : récolter, poser un bâtiment, transférer vers une machine |
| **Clic droit** | Pendant une pose sur la grille : annuler l'étape en cours (par exemple le point de départ d'un belt) |
| **Molette** ou **1 à 9** | Choisir la rune du bâton |
| **Clic droit** sur un emplacement d'inventaire | Diviser la pile en deux (la moitié va dans un emplacement libre) |
| **Glisser-déposer** (+ **Maj**) | Dans l'inventaire et les machines : déplacer une pile, échanger, fusionner ; avec Maj, ne déplacer que la moitié |
| **E** | Ouvrir une machine ou un coffre |
| **I** | Inventaire |
| **B** | Menu de construction |
| **R** | Tourner l'objet en cours de pose |
| **X** | Démolir et rembourser |
| **Échap** | Annuler la pose en cours, sinon ouvrir la pause |
| **F1** | Ouvrir ou fermer le menu pause |
| **F10** | Menu des emplacements de sauvegarde |

Dans l'éditeur Unreal, Échap arrête la session de test : utiliser F1 pour la pause. En jeu lancé hors de l'éditeur, Échap et F1 font la même chose.

Les touches F5 et F9 (sauvegarde et chargement rapides) ont été retirées : la sauvegarde et le chargement se font avec les boutons du menu pause. Le menu pause contient Reprendre, Sauvegarder, Charger, Option, Retour au menu et Quitter, et rappelle les touches dans le panneau « Comment jouer ».

## Cible GDD (prévu, non implémenté)

| Touche | Action prévue |
| --- | --- |
| **P** | Page de statistiques de production |

Les profils de clavier AZERTY et QWERTY sont également prévus.

## Documentation

- Les choix techniques sont documentés dans le dossier [ADR](ADR/).
- La [documentation technique](Documentation_technique.docx) décrit l'architecture. Sa partie 2 est la déclaration d'intention sur l'utilisation de l'IA : le projet est développé avec l'aide d'un assistant d'IA (Claude, d'Anthropic), qui modifie une partie du projet dans l'éditeur et rédige les ADR et la documentation, sous ma direction et avec mes tests en jeu.
