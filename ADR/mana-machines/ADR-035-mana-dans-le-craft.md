# ADR-035 — Consommation de mana au démarrage d'un craft dans BP_IO_Factory

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : mana des machines (`ADR/mana-machines/`)
- **Tâches roadmap** : M13, C03
- **Complète** : ADR-023, ADR-033

## Contexte

ADR-023 et ADR-033 ont doté `BP_BaseFactory` d'une réserve de mana (`ManaStorage` = 100, `MaxManaStorage` = 100), d'un interrupteur `bRequiresMana` (faux par défaut), d'un coût `EnergyCostPerCraft` (int, 10) et des fonctions `ConsumeMana(Amount) -> Success` et `ReceiveMana(Amount)`. `BP_Extractor` consomme déjà du mana (Branch `bRequiresMana` → `ConsumeMana(EnergyCostPerCraft)` → Branch `Success`), mais les machines de transformation (`BP_IO_Factory` et ses enfants `BP_Furnace`, `BP_Forge`, `BP_Sawmill`) n'en consommaient pas.

Déroulé existant de `BP_IO_Factory.TryStartCraft` :
1. `Switch on E_Machine_State` : seul `NewEnumerator0` (état repos) continue.
2. Branch : `ValidRecipe?` ET quantité en entrée ≥ `InputNeed`.
3. Branch : sortie vide, sinon Branch : même item ET place suffisante dans la pile de sortie (sinon `MachineState = NewEnumerator2`, sortie bloquée).
4. Reroute → `Set members in Inventory Slot` (retire `InputNeed` de `InputStorage`) → `Call Consume Item` → `Parent: TryStartCraft` (dans `BP_BaseFactory` : `Set MachineState`, `LastUpdateTime`, timer de craft `BaseCraftTime / Speed`).

## Décision

Le contrôle de mana est inséré dans `TryStartCraft` de `BP_IO_Factory`, **après toutes les vérifications** (recette, entrée, sortie) et **avant la consommation des items d'entrée**, c'est-à-dire sur la liaison Reroute → `Set members in Inventory Slot`. C'est le point le moins invasif :
- le mana n'est dépensé que si le craft peut réellement démarrer ;
- les items ne sont pas retirés si le mana manque (pas de perte d'items) ;
- `BP_BaseFactory` et `StartCraft` ne sont pas modifiés.

Logique ajoutée :
- `Branch(bRequiresMana)` — faux : on va directement à `Set members in Inventory Slot` (comportement strictement inchangé) ;
- vrai : `ConsumeMana(EnergyCostPerCraft)` (conversion int → float insérée automatiquement) → `Branch(Success)` ;
  - vrai : `Set members in Inventory Slot` → suite inchangée ;
  - faux : rien (sortie non reliée) ; le craft ne démarre pas, l'état reste au repos (`NewEnumerator0`).

`bRequiresMana` reste à faux par défaut : aucune machine existante ne change de comportement tant qu'on ne l'active pas (par classe ou par instance).

## Conséquences

- Avec `bRequiresMana` = faux, le comportement des fours, forges et scieries est identique à avant.
- Avec `bRequiresMana` = vrai, chaque craft coûte `EnergyCostPerCraft` mana, prélevé au démarrage (pas en continu, pas remboursé si le craft était interrompu).
- **Relance après échec** : `TryStartCraft` est appelé depuis l'EventGraph de `BP_IO_Factory` à trois endroits : (1) après réception d'un item (Branch sur `Not Equal (Enum)` de l'état machine, après `Set ValidRecipe?`), (2) à la fin d'un craft (`Call Create Item` → `Set MachineState = NewEnumerator0` → `TryStartCraft`), (3) **à chaque réception de mana** (override `Event ReceiveMana`, ajouté dans un second temps, voir Réalisation). Une machine bloquée faute de mana redémarre donc dès qu'elle reçoit assez de mana, sans attendre un nouvel item.
- **Pas de double démarrage** : la garde existante suffit. `TryStartCraft` (IO) commence par `Switch on E_Machine_State` et ne continue que sur `NewEnumerator0` (repos) ; le parent `BP_BaseFactory.TryStartCraft` passe l'état à `NewEnumerator1` dès le démarrage. Recevoir du mana pendant un craft (ou quand la sortie est bloquée, `NewEnumerator2`) n'a donc aucun effet sur le craft.
- **Duplication de logique** : l'override de `ReceiveMana` n'appelle pas le parent (voir Réalisation) mais reproduit son corps. Si `BP_BaseFactory.ReceiveMana` évolue, l'override de `BP_IO_Factory` doit être mis à jour à la main, sinon les machines IO divergeront.
- Aucun état « manque de mana » n'est exposé (l'état reste « repos ») : l'UI ne peut pas encore le signaler.

## Réalisation

- `/Game/Blueprint/Factory/BP_IO_Factory`, graphe `TryStartCraft` : ajout de 5 nœuds (Get `bRequiresMana`, Branch, Get `EnergyCostPerCraft`, `ConsumeMana`, Branch) + 1 nœud de conversion `To Float (Integer)` auto-inséré. Une seule liaison existante remplacée : `Reroute Node.OutputPin → Set members in Inventory Slot.execute`, désormais `Reroute → Branch(bRequiresMana)`. Chaîne vérifiée par lecture du graphe.
- `BP_IO_Factory` compilé (0 erreur, 0 avertissement) et sauvegardé.
- `BP_BaseFactory` lu, non modifié.

**Second temps : relance du craft à la réception de mana.**
- `ReceiveMana` (fonction Blueprint de `BP_BaseFactory`, entrée `Amount` float, sans sortie) est surchargeable ; comme toute fonction sans valeur de retour, Unreal la surcharge sous forme d'**événement** (`Event ReceiveMana`) dans l'EventGraph, pas comme graphe de fonction.
- L'outil d'automatisation ne sait pas créer un nœud « Parent: ReceiveMana » lié (le `K2Node_CallParentFunction` créé n'a aucun pin et disparaît à la compilation). Appeler `ReceiveMana` sur self aurait provoqué une récursion infinie.
- Alternative retenue, la moins invasive (tout reste dans `BP_IO_Factory`, `BP_BaseFactory` et `BP_FortuneGenerator` intacts) : l'override **reproduit le corps du parent** puis relance le craft :
  `Event ReceiveMana` → `Set ManaStorage = Clamp(ManaStorage + Amount, 0, MaxManaStorage)` → `TryStartCraft`.
  Corps du parent vérifié par lecture : exactement `Set ManaStorage(Clamp(ManaStorage + Amount, Min 0, Max MaxManaStorage))`.
- Appels existants à `ReceiveMana` (ex. `BP_FortuneGenerator`) inchangés : ils passent par le dispatch virtuel et atteignent l'override pour les machines IO.
- Amélioration possible : remplacer le corps dupliqué par un vrai nœud « Parent: ReceiveMana » à la main dans l'éditeur (clic droit sur l'événement → *Add Call to Parent Function*), ce qui supprime la duplication.
- `BP_IO_Factory` compilé (0 erreur, 0 avertissement) et sauvegardé.
- `BP_Furnace`, `BP_Forge`, `BP_Sawmill` recompilés **et sauvegardés** : UpToDate, 0 erreur, 0 avertissement (aucune modification de leur contenu).
- Non testé en jeu (pas de Play In Editor).

Reste à faire :
- Éventuellement remplacer le corps dupliqué de l'override par un appel parent (manuel, voir ci-dessus).
- Éventuellement un état/indicateur « manque de mana » pour l'UI (`WBP_IO_Factory`).
- Activer `bRequiresMana` sur les machines voulues et tester en jeu.
