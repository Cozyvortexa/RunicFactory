# ADR-032 — Récolte à consommation continue et message de mana du transfert

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : récolte manuelle (`ADR/recolte-manuelle/`)
- **Tâches roadmap** : M04
- **Complète** : ADR-022, ADR-029, ADR-031

## Contexte

Le GDD fixe la rune Récolte à 10 mana/s en continu. Le test en jeu montre que la récolte retire 20 mana d'un coup par item, alors que le transfert d'énergie consomme en continu. Quand le mana manque pendant un transfert, aucun message n'apparaît.

## Décision

- Le gisement est interrogé à chaque image tant que le clic est tenu. Il prélève 2 mana toutes les 0,2 s (10 mana/s) via `TrySpend`.
- Une progression `HarvestProgress` (sur `BPC_Mana`, donc globale au joueur) gagne 0,2 s à chaque prélèvement réussi. À 2,0 s (`HarvestDuration`), l'item est donné et la progression repart de zéro : un item par 2 s, soit 20 mana par item comme avant.
- Si plus d'une demi-seconde s'écoule entre deux prélèvements (clic relâché, autre gisement, manque de mana), la progression repart de zéro.
- Variables renommées pour refléter le sens : `ManaCostPerItem` devient `ManaCostPerTick` (2) et `HarvestCooldown` devient `HarvestTickInterval` (0,2).
- `BP_Staff.TransferToMachine` : quand `TrySpend` échoue, le message « Pas assez de mana » s'affiche (clé `NoMana`).

## Conséquences

- La jauge de mana descend progressivement pendant la récolte, comme pendant le transfert.
- Relâcher le clic en cours de route fait perdre la progression de l'item en cours (le mana déjà dépensé est perdu).
- Non testé en jeu.

## Réalisation

- `BPC_Mana` : variable `HarvestProgress`. `BP_MinableArea` : variable `HarvestDuration` (2,0), variables renommées, valeurs par défaut 2 mana et 0,2 s. L'écart maximal entre deux prélèvements avant remise à zéro est codé en dur à 0,5 s.
- Les trois blueprints compilent. Les deux gisements du niveau ont reçu les nouvelles valeurs par défaut.
- Les nœuds de l'ancien délai par gisement restent dans le graphe, sans effet.

## Ajustement après test

- Le test en jeu a jugé 2 s par item beaucoup trop lent. `HarvestDuration` passe à 0,5 s : un item toutes les 0,5 s, soit 5 mana par item à 10 mana/s.
- Cet écart avec le GDD (1 item / 2 s) est volontaire et réglable. Il est à reporter dans l'équilibrage (tâche E06) et à valider au prochain test.
