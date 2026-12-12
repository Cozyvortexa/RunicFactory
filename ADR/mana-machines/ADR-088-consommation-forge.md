# ADR-088 — Consommation de mana de la forge

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-12
- **Fonctionnalité** : réseau de mana (`ADR/mana-machines/`)
- **Tâches roadmap** : M13, M15
- **Complète** : ADR-085

## Contexte
Le GDD prévoit 20 mana/s pour l'extracteur et la fonderie, et 40 mana/s pour la forge de tier 1 (machine rapide ; les notes parlaient de « forge 20/s »). `BP_Forge` héritait du défaut 20 de `BP_BaseFactory` (ADR-081, qui prévoyait ce réglage « plus tard »). Selon l'ADR-085, la demande réelle est `max(ManaDemandPerSecond, EnergyCostPerCraft / GetActionDurationSeconds)` (plafonnée à `MaxManaStorage × 5`) ; `ManaDemandPerSecond` est donc un plancher de demande.

## Décision
- `ManaDemandPerSecond` de `BP_Forge` passe de 20 à 40 (valeur GDD). Les autres machines ne changent pas.
- Valeurs relues sur `BP_Forge` : `EnergyCostPerCraft` = 10, `MaxManaStorage` = 100, `ManaStorage` = 100, `bRequiresMana` = vrai, `Speed` = 1. Liste de recettes : une seule, `CutStone`.
- Durée de la recette (relue dans `DT_Basic_Recipe`, `TimeToMake`) : `CutStone` = 2 s. Le besoin du craft est donc 10 / 2 = **5 mana/s**, inférieur au plancher : la demande réelle de la forge est `max(40, 5)` = **40 mana/s** tant que le stockage n'est pas plein (0 sinon). Elle ne passe jamais sous le coût d'un craft.
- Cohérence : un craft coûte 10 pour un stock de 100 (10 crafts d'avance) ; le plafond de demande est 500, bien au-dessus de 40. Pas de modification du coût par craft ni du stockage.
- Recettes de `DT_Basic_Recipe` (information, la forge n'utilise que `CutStone`) : Raffinage 0,2 s (50/s), SmeltIron 1 s (10/s), SmeltCopper 1 s (10/s), CutStone 2 s (5/s), MakePlank 2 s (5/s). Si une recette plus rapide que 0,25 s était ajoutée à la forge, la formule ADR-085 relèverait la demande au-delà de 40 automatiquement.

## Réalisation
- `set_default` de `ManaDemandPerSecond` = 40 sur la classe `BP_Forge` (aucun acteur placé à mettre à jour : `instancesUpdated` = 0).
- `BP_Forge` compilé et sauvegardé : 0 erreur, 0 avertissement ; valeur relue : 40.
- Restent à vérifier en jeu : une forge sur un réseau avec générateur reçoit bien 40 mana/s tant que le stock n'est pas plein, et le bilan du réseau reste équilibré (une forge pleine ne demande plus rien). Le comportement réel de `GetActionDurationSeconds` en cours de craft (BaseCraftTime = 0 tant qu'aucune recette n'est choisie, d'où le plancher à 40) n'a pas été testé.
