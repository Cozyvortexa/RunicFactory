# ADR-116 — Ancrage des ports sur la grille et relance de la fabrication

- Statut : Acceptée (à confirmer en jeu)
- Date : 2026-12-16
- Fonctionnalité : pose de belts entre machines posées en jeu ; fabrication de la fonderie
- Tâches roadmap : correctifs
- Complète : ADR-115, ADR-108 (empreinte sur grille)

## Contexte
1. Avec une machine posée en jeu, le trajet du belt s'affiche en vert, mais au clic il clignote en rouge ; on pouvait relier une sortie à une sortie mais pas une entrée à une sortie.
2. La fonderie ne produisait toujours pas dans certaines parties.

## Diagnostic
1. Les machines de transformation ont une empreinte de 1x2 cases, et leurs ports sont à 70 unités du centre. `GetGridAnchor` cherchait la case située 25 unités plus loin (95 unités du centre), donc encore dans l'empreinte (100). Une machine posée en jeu enregistre ses cases dans la grille, la case d'ancrage était occupée par la machine elle-même, et `CanPlace` rendait le trajet invalide. Les machines de la scène ne sont pas enregistrées dans la grille, ce qui masquait le défaut. Vérifié dans le Play : ancrage de l'entrée à la case (20,21), occupée par la fonderie.
2. `Set focus recipe` annule le minuteur de fabrication. L'événement « Get item » l'appelait quand un minerai arrivait dans un emplacement vide, même pendant une fabrication (l'entrée est vidée au démarrage de la fabrication), puis ne relançait rien car l'état « fabrication » est ignoré : état 1 sans minuteur, bloqué.

## Décision
1. `BP_BasePort.GetGridAnchor` : décalage de 55 unités au lieu de 25 (la case ancrée est la première case hors de l'empreinte, pour 1x1 comme pour 1x2).
2. `BP_IO_Factory`, événement « Get item » : si la machine est déjà en fabrication, on ne recalcule pas la recette ; on appelle seulement `TryStartCraft`. Ce garde-fou (ADR-115) ne relance que si le minuteur n'est plus actif.

## Réalisation
- Après correction, l'entrée d'une fonderie posée en jeu s'ancre à la case (20,22), hors de l'empreinte (20-21).
- Blueprints `BP_BasePort` et `BP_IO_Factory` compilés et sauvegardés.

## Limites
- Non testé avec un vrai clic de pose de belt (pas de souris dans la session). À confirmer en jeu : pose entre deux machines posées en jeu, et fonderie alimentée par belt.
- Les belts déjà posés dans une sauvegarde ancienne gardent leurs cases.

## Reste à faire
- Confirmer en jeu, puis mettre à jour la roadmap et la documentation technique.
