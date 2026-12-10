# ADR-023 — Mana des machines (réserve interne et consommation par craft)

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : mana des machines (`ADR/mana-machines/`)
- **Tâches roadmap** : C03, M15
- **Complète** : ADR-017

## Contexte

Le GDD donne des coûts en mana par seconde (extracteur 10/s à 1 item/s, fonderie 10/s à 1 item/s au tier 1) et une réserve de mana propre à chaque machine au tier 1 (100).
Le projet porte `EnergyCostPerCraft` (10) dans `BP_BaseFactory`, mais aucun nœud ne le consomme.

Un coût de 10 par craft, avec un craft par seconde, donne exactement 10 mana/s : le modèle « coût par craft » est équivalent au GDD au tier 1 et reste valable aux tiers suivants en ajustant le coût (coût = mana/s × durée du craft).

Aujourd'hui rien ne permet de recharger une machine (rune Transfert d'énergie et générateurs non faits). Imposer le mana maintenant arrêterait toutes les machines après 10 crafts.

## Décision

Dans `BP_BaseFactory` :
- `ManaStorage` (100) et `MaxManaStorage` (100), éditables sur chaque instance.
- `bRequiresMana` (faux par défaut) : tant qu'il est faux, la machine ne consomme rien. Il sera passé à vrai quand la rune Transfert d'énergie et le générateur de fortune existeront.
- `ConsumeMana(Amount) -> Success` : retire le mana si la réserve suffit.
- `ReceiveMana(Amount)` : ajoute du mana, borné à `MaxManaStorage` (utilisé plus tard par le Transfert et les générateurs).

Dans `BP_Extractor`, l'événement `ExtractItem` passe par un contrôle : si `bRequiresMana`, il appelle `ConsumeMana(EnergyCostPerCraft)` et n'extrait que si le résultat est vrai ; sinon il extrait comme avant.

La fonderie manuelle garde pour l'instant son propre `InternalPowerStorage` (entier, 200) ; son alignement sur `ManaStorage` est une tâche suivante.

## Remarque sur l'extracteur

`ExtractionRatePerSecond` sert d'**intervalle en secondes** de la minuterie, pas de débit : la valeur 1,0 donne 1 item/s, mais 2,0 donnait 0,5 item/s. À renommer (par exemple `ExtractionIntervalSeconds`) pour éviter l'erreur.

## Conséquences

- Aucun changement de comportement tant que `bRequiresMana` est faux.
- Reste à faire : recharge des machines, jauge de mana par machine dans leur widget, passage de la fonderie à `ManaStorage`.

## Réalisation

- `BP_BaseFactory` : variables `ManaStorage`, `MaxManaStorage`, `bRequiresMana` et fonctions `ConsumeMana`, `ReceiveMana`. Compile sans erreur.
- `BP_Extractor` : `ExtractItem` passe par un `Branch` sur `bRequiresMana`, puis `ConsumeMana(EnergyCostPerCraft)` et un second `Branch` ; la seule liaison remplacée est celle qui menait de `ExtractItem` à `IncrementeItem`. Compile sans erreur.
- `ExtractionRatePerSecond` renommé en `ExtractionIntervalSeconds` dans `BP_Extractor` (les nœuds du graphe suivent le renommage).
