# ADR-022 — Récolte manuelle au mana

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : récolte manuelle (`ADR/recolte-manuelle/`)
- **Tâche roadmap** : M04
- **Liée à** : ADR-017 (mana du joueur)

## Contexte

`BP_MinableArea` donne 1 item (`ItemGiveWhenMine`) à chaque événement Interact, sans délai ni coût.
Le GDD fixe la récolte à la main à 1 item toutes les 2 s, pour 20 mana par item (10 mana/s pendant 2 s).

## Décision

Dans `BP_MinableArea` :
- Variables : `HarvestCooldown` (2.0), `ManaCostPerItem` (20), `LastHarvestTime`.
- À Interact : si le délai depuis `LastHarvestTime` est inférieur à `HarvestCooldown`, ne rien faire.
- Sinon, appeler `TrySpend(ManaCostPerItem)` sur le composant `Mana` du personnage. L'item n'est donné que si `Success` est vrai ; sinon message « Pas assez de mana ».

## Conséquences

- La récolte devient plus lente et coûteuse que l'extracteur, ce qui pousse à automatiser.
- Valeurs provisoires, à équilibrer.

## Réalisation

- `BP_MinableArea` : variables `HarvestCooldown` (2.0), `ManaCostPerItem` (20), `LastHarvestTime` (-1000, pour autoriser la première récolte).
- Dans l'événement Interact, un `Branch` vérifie que `GetTimeSeconds >= LastHarvestTime + HarvestCooldown`. Si oui, `TrySpend(ManaCostPerItem)` est appelé sur le composant `Mana` du joueur.
- Si `Success` est vrai, `LastHarvestTime` est mis à jour puis la logique existante donne l'item. Sinon, message « Pas assez de mana ».
- Un seul lien existant a été repointé : `Interact.then`, qui allait vers le `Branch(ValidItem?)`, passe maintenant par le nouveau `Branch`, qui rejoint ensuite l'ancien. Aucun nœud supprimé.
- Le blueprint compile sans erreur.

## Dette

- Non testé en Play In Editor.
- Si le cooldown n'est pas écoulé, la récolte est ignorée sans message.
- Le coût de 20 est prélevé d'un coup, et non à 10 mana/s pendant 2 s.
