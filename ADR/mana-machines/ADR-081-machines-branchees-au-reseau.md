# ADR-081 — Machines branchées au réseau de mana (BP_BaseFactory)

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-11
- **Fonctionnalité** : réseau de mana (`ADR/mana-machines/`)
- **Tâches roadmap** : M17
- **Complète** : ADR-078, ADR-075

## Contexte
L'ADR-078 a introduit le cœur du réseau en C++ (`UManaNetworkSubsystem`, `AManaPylon`, `AManaGenerator`, interface `IManaConsumer`). Il restait à brancher les machines existantes du tier 1 (`BP_BaseFactory` et ses enfants) sur ce réseau, sans créer un second modèle de consommation : le réseau recharge le stockage de mana existant (ADR-023, ADR-035, ADR-075).

## Décision
- `BP_BaseFactory` implémente l'interface native `ManaConsumer` (`/Script/RunicFactory.ManaConsumer`).
- Nouvelle variable `ManaDemandPerSecond` (float, défaut 20, publique, catégorie `Mana`). Les enfants héritent de 20 ; `BP_Forge` reste à 20 (le GDD prévoit 40 pour une machine de fabrication, à régler plus tard dans les défauts de classe).
- `GetManaDemandPerSecond` renvoie `ManaDemandPerSecond` si `bRequiresMana` ET `ManaStorage < MaxManaStorage`, sinon 0.
- `SupplyMana(Amount)` appelle `ReceiveMana(Amount)` sur self. `ReceiveMana` est une fonction du parent, surchargée en événement dans `BP_IO_Factory` (ADR-035) : l'appel sur self passe donc par la version la plus dérivée (plafonnement, relance de `TryStartCraft`).
- Enregistrement : deux fonctions publiques dans `BP_BaseFactory`, `RegisterToManaNetwork` et `UnregisterFromManaNetwork` (Get Mana Network, IsValid, RegisterMachine / UnregisterMachine avec self). Elles sont appelées par `Event BeginPlay` et `Event EndPlay` du parent. Les fonctions séparées permettent à un enfant qui ne rappelle pas le parent de s'enregistrer d'un seul nœud.

## Réalisation
- Interface ajoutée par `implement_interface` : `GetManaDemandPerSecond` est devenu un graphe de fonction (avec sortie), `SupplyMana` un événement dans l'EventGraph de `BP_BaseFactory`.
- `GetManaDemandPerSecond` : Branch sur `bRequiresMana AND (ManaStorage < MaxManaStorage)` ; vrai : renvoie `ManaDemandPerSecond`, faux : renvoie 0.0.
- Vérification des enfants : `BP_IO_Factory`, `BP_Extractor`, `BP_Forge` ont tous un Event BeginPlay qui contient déjà un nœud `Parent: BeginPlay` ; `BP_Furnace` et `BP_Sawmill` n'ont que les événements stub. Aucun enfant n'a donc eu besoin d'être modifié, et aucun enregistrement en double n'est créé (`RegisterMachine` fait de toute façon `AddUnique`).
- `BP_Extractor` hérite bien de `BP_BaseFactory` (ADR-023) : il est branché au réseau comme les autres machines.
- `BP_FortuneGenerator` et `BP_BasicStorage` héritent directement d'`Actor` (tag ParentClass) : non concernés.
- Compilés et sauvegardés sans erreur ni avertissement : `BP_BaseFactory`, `BP_IO_Factory`, `BP_Extractor`, `BP_Forge`, `BP_Furnace`, `BP_Sawmill`. Valeur par défaut de `ManaDemandPerSecond` relue sur `BP_Forge` : 20.

## Reste à faire
- Test en jeu : poser `BP_ManaPylon` et `BP_ManaGenerator` (autres tâches M17/M18), placer une machine à portée, vérifier que `ManaStorage` remonte jusqu'à `MaxManaStorage` et que la demande tombe à 0 une fois la machine pleine.
- Régler `ManaDemandPerSecond` à 40 pour les machines de fabrication (`BP_Forge`) selon le GDD, si souhaité.
- Vérifier en PIE qu'une machine pleine ne fait pas sauter un réseau sans générateur (demande 0) et que `ReceiveMana` relance bien le craft de `BP_IO_Factory` via `SupplyMana`.
- Aucun appel parent n'a été ajouté à `Event EndPlay` des enfants : aucun ne le surcharge actuellement. À surveiller si un enfant le surcharge plus tard.
