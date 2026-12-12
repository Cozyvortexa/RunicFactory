# ADR-089 — Marge de recharge de la réserve de mana

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-12
- **Fonctionnalité** : réseau de mana (`ADR/mana-machines/`)
- **Tâches roadmap** : M15, M17
- **Corrige** : ADR-085

## Contexte
Test d'un extracteur avec `ExtractionIntervalSeconds` = 0,25 : 10 mana / 0,25 s = 40 mana/s. Le panneau affiche « Réseau : +40 mana/s » et « Consommation : 40.0 mana/s », mais la jauge reste autour de 14/100, tombe parfois à 0 et ne remonte jamais.

## Cause
Avec l'ADR-085, la demande vaut `max(ManaDemandPerSecond, EnergyCostPerCraft / durée)`, soit exactement la consommation réelle de la machine. Le réseau livre `demande × dt`, donc la livraison est égale à la consommation : le bilan du stock est nul, la réserve ne se recharge jamais et la machine n'a aucune marge pour remonter son stock.

## Décision
- Nouvelle variable `ManaRefillMargin` (float, défaut 10, publique / EditAnywhere, catégorie `Mana`) sur `BP_BaseFactory` : marge en mana/s pour recharger la réserve.
- `GetManaDemandPerSecond` : si `bRequiresMana` et `ManaStorage < MaxManaStorage`, renvoie `min(max(ManaDemandPerSecond, consommation + ManaRefillMargin), MaxManaStorage × 5)` avec `consommation = SafeDivide(EnergyCostPerCraft, GetActionDurationSeconds)` ; sinon 0 (inchangé). Plafond et protection contre la division par zéro conservés (durée ≤ 0 : consommation 0, donc demande = max(`ManaDemandPerSecond`, marge)).
- Les panneaux continuent d'afficher la consommation réelle (sans la marge) : `WBP_IO_Factory` et `WBP_Extractor` calculent `EnergyCostPerCraft / GetActionDurationSeconds` et n'appellent pas `GetManaDemandPerSecond` ; ils ne sont pas modifiés.

| Machine | Consommation | Demande avant | Demande après |
|---|---|---|---|
| Extracteur 0,25 s | 40 | 40 | 50 |
| Extracteur 1 s | 10 | 20 | 20 (max(20, 20)) |
| Forge (plancher 40, cons. 5) | 5 | 40 | 40 (max(40, 15)) |
| Four, Raffinage (0,2 s) | 50 | 50 | 60 |

## Réalisation
- `BP_BaseFactory` : variable `ManaRefillMargin` ajoutée ; dans `GetManaDemandPerSecond`, nœud `Add (Float)` entre `Safe Divide` et l'entrée B du `Max (Float)`, avec `Get ManaRefillMargin`. Aucun override de `GetManaDemandPerSecond` dans les enfants.
- Compilé et sauvegardé : 0 erreur, 0 avertissement. Valeur par défaut 10 relue sur `BP_Forge` et `BP_Extractor` (héritée). Aucun acteur placé à mettre à jour.
- À vérifier en jeu : l'extracteur à 0,25 s remonte sa jauge de ~10 mana/s jusqu'à 100 puis la demande tombe à 0 ; le bilan du réseau tient compte de la demande accrue (four Raffinage : 60 mana/s par four).
