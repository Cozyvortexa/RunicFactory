# ADR-077 — Indicateur « Mana insuffisant » sur les machines

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-11
- **Fonctionnalité** : mana des machines (`ADR/mana-machines/`)
- **Tâches roadmap** : M15
- **Complète** : ADR-076

## Contexte
L'ADR-076 a ajouté la jauge de mana (barre bleue + texte « 42 / 100 ») dans `WBP_IO_Factory` et `WBP_Extractor`, avec « Manque de mana » en rouge quand `ManaStorage` = 0. Le test en jeu a montré un trou : une machine à 4 mana dont chaque action coûte plus (`ConsumeMana` échoue silencieusement) est à l'arrêt sans aucune explication, car le compteur normal s'affiche.

Coût réel d'une action, relevé dans les graphes :
- `BP_IO_Factory.TryStartCraft` (ADR-035) : `ConsumeMana(Amount = float(EnergyCostPerCraft))`. Le coût est une variable de la machine (int, héritée de `BP_BaseFactory`, défaut 10), pas de la recette ni une valeur en dur.
- `BP_Extractor.ExtractItem` (EventGraph) : `ConsumeMana(Amount = float(EnergyCostPerCraft))`, même variable (défaut 10).

## Décision
- Ajouter une fonction pure `GetManaCostPerAction() -> Cost : float` sur `BP_IO_Factory` et sur `BP_Extractor`. Elle renvoie `float(EnergyCostPerCraft)`, soit exactement le montant passé à `ConsumeMana`. Le coût ne dépend pas de la recette sur `BP_IO_Factory`, donc la recette active n'intervient pas. `BP_BaseFactory` n'est pas modifié.
- Dans `UpdateManaGauge` des deux widgets : si `bRequiresMana` et 0 < `ManaStorage` < coût, le texte devient orange « Mana insuffisant : X / Y requis » (entiers arrondis, stock / coût). `ManaStorage` = 0 garde « Manque de mana » en rouge. Sinon le compteur normal s'affiche en blanc.
- La barre, le timer 0,2 s, la barre de progression de craft (ADR-069) et le glisser-déposer ne sont pas touchés.

## Réalisation
- `BP_IO_Factory` et `BP_Extractor` : nouvelle fonction pure `GetManaCostPerAction` (Get `EnergyCostPerCraft` → `To Float (Integer)` → sortie `Cost`).
- `WBP_IO_Factory` et `WBP_Extractor` (EventGraph, événement `UpdateManaGauge`) : à la suite du `SetText` du compteur (branche ManaStorage > 0), ajout d'un `Branch` sur `ManaStorage < GetManaCostPerAction()` (appelé sur `IO_FactoryRef` / `ExtractorRef`).
  - Vrai : `SetColorAndOpacity` orange (1, 0.5, 0) puis `SetText` avec la chaîne `Mana insuffisant : <Round(ManaStorage)> / <Round(Cost)> requis`.
  - Faux : `SetColorAndOpacity` blanc, pour restaurer la couleur du compteur après un état insuffisant.
- Les quatre assets sont compilés sans erreur ni warning et sauvegardés.
- Test en jeu à faire : mettre `ManaStorage` à 4 sur une fonderie et un extracteur (coût 10) : texte orange « Mana insuffisant : 4 / 10 requis ». À 0 : « Manque de mana » rouge. À 42 : « 42 / 100 » blanc. Vérifier aussi qu'au retour du mana le texte redevient blanc.
