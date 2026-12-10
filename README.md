# Runic Factory

Jeu de factory/automatisation en vue à la première personne, dans un univers steampunk semi-magique, développé sous Unreal Engine pour PC (Steam). Le joueur est un ingénieur magicien qui construit des lignes de production alimentées en mana. L'objectif final est de construire et de lancer un satellite depuis un canon orbital.

## État actuel du projet

Prototype en cours. Déjà présent :

- Personnage à la première personne (déplacement, visée).
- Hotbar et inventaire (piles, déplacement, transfert).
- Pose de bâtiments sur grille, avec consommation des items à la pose.
- Belts (tuyaux) posés en L, avec connexion entre belts.
- Machines de base : extracteur, fonderie, fonderie manuelle, stockage, reliées par des ports et des câbles.
- Interface de machine ouverte avec la touche E.

Pas encore implémenté : mana du joueur, runes, réseau de pylônes, tiers et objectifs de livraison, sauvegarde.

## Contrôles actuels

| Touche | Action |
| --- | --- |
| **ZQSD** | Se déplacer |
| **Souris** | Regarder |
| **Clic gauche** | Utiliser l'objet sélectionné (poser un bâtiment, par exemple) |
| **Clic droit** | Tirer un câble (premier clic sur le premier point, deuxième clic sur le point d'arrivée) |
| **Molette** | Changer l'objet sélectionné |
| **E** | Interagir avec les machines |

## Cible GDD (prévu, non implémenté)

Ces contrôles sont définis dans le GDD mais n'existent pas encore dans le projet :

| Touche | Action prévue |
| --- | --- |
| **B** | Menu de construction |
| **X** | Démolition (remboursement) |
| **P** | Page de statistiques de production |
| **1 à 9 / molette** | Barre de runes du bâton |

Les profils de clavier AZERTY et QWERTY sont également prévus.

## Décisions d'architecture

Les choix techniques sont documentés dans le dossier [ADR](ADR/).
