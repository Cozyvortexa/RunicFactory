# ADR-078 — Réseau de mana : pylônes, générateur provisoire, disjoncteur (C++)

- **Statut** : C++ écrit, à compiler (éditeur fermé) ; partie Blueprint à faire après compilation
- **Date** : 2026-12-11
- **Fonctionnalité** : réseau de mana (`ADR/mana-machines/`)
- **Tâches roadmap** : M17, M18, M19
- **Complète** : ADR-023, ADR-026, ADR-075

## Contexte
Le GDD (section « Pylônes et câblage ») décrit le réseau du tier 2 :
- un pylône se pose depuis le menu de construction et se relie **automatiquement** à ses voisins par des arcs visibles ;
- chaque pylône a une **portée de liaison** et un **nombre maximal de connexions** ;
- chaque machine se connecte à un pylône proche et consomme du mana en continu ;
- si la production ne couvre pas la demande, **tout le réseau saute** (coupure complète) ;
- un **disjoncteur** sur chaque pylône permet de relancer le réseau ;
- accumulateur et interrupteur viennent ensuite (V07, V08) ;
- note technique du GDD : un graphe de pylônes et de machines, **recalculé uniquement quand la topologie change** ;
- chiffres : machine simple 20 mana/s au tier 2, machine de fabrication 40 ; chaudière runique 300 mana/s.

Aujourd'hui, le mana d'une machine vient de son stockage de 100 (ADR-023, 075), rechargé à la main ou par le générateur de fortune (ADR-026). Il n'existe ni pylône, ni générateur de réseau.

## Décision
Le cœur du réseau est écrit en **C++** (fichiers `ManaNetwork.h` / `ManaNetwork.cpp`). Il est testable et indépendant des graphes Blueprint. Les Blueprints se limitent au visuel, à l'interaction et au branchement des machines.

### Classes
- **`UManaNetworkSubsystem`** (sous-système de monde, avec tick) : tient la liste des pylônes et des machines.
  - Il recalcule la topologie uniquement quand un pylône ou une machine apparaît ou disparaît (indicateur « dirty »).
  - Il évalue l'équilibre toutes les 0,2 s.
  - Accès Blueprint : nœud `Get Mana Network` (statique) puis `RegisterMachine` / `UnregisterMachine`.
- **`AManaPylon`** (Blueprintable) : propriétés réglables par Blueprint :
  - `LinkRange` 1500 uu, `MaxPylonLinks` 4, `MachineRange` 1000 uu, `MaxMachines` 8 ;
  - `LinkThickness`, `LinkAnchorOffset`, `LinkMesh` (cylindre du moteur par défaut), `LinkMaterial` et `LinkMaterialTripped`.
  - Fonctions : `ResetBreaker`, `TripBreaker`, `IsTripped`, `GetNetworkStats`, `GetLinkedPylons`, `GetConnectedMachines`.
  - Événements : `OnBreakerChanged(bool)`, `OnLinksChanged`.
  - Les arcs sont des cylindres étirés entre deux points (un par lien pylône-pylône, un par machine raccordée), créés et mis à jour par le C++.
- **`AManaGenerator`** (Blueprintable) : générateur provisoire du tier 2 (M18). `ManaPerSecond` 300 (valeur de la chaudière runique), `bActive`. `GetCurrentOutput` est surchargeable pour que la chaudière réelle (V06) y mette sa logique de combustible. Il se raccorde à un pylône comme une machine.
- **`IManaConsumer`** (interface Blueprint) : deux fonctions à implémenter par `BP_BaseFactory` :
  - `GetManaDemandPerSecond() -> float` ;
  - `SupplyMana(Amount)`.
- **`FManaNetworkStats`** : production, demande, nombre de pylônes / machines / générateurs, état coupé. C'est la source du futur panneau de réseau (V12).

### Règles de topologie
1. **Liens pylône-pylône** : toutes les paires à moins de `min(LinkRange)` sont listées, triées par distance, puis liées tant que les deux pylônes ont encore une connexion libre. Le résultat est déterministe.
2. **Machines et générateurs** : chacun se raccorde au pylône le plus proche à portée qui a encore de la place.
3. **Un réseau** est une composante connexe du graphe de pylônes.

### Règles d'équilibre (toutes les 0,2 s)
- **Production** d'un réseau = somme de `GetCurrentOutput` de ses générateurs.
- **Demande** = somme de `GetManaDemandPerSecond` de ses machines.
- Si `Demande > Production` (et `Demande > 0`) : **tout le réseau saute**, tous ses pylônes passent en état coupé et plus aucun mana n'est distribué.
- Sinon, chaque machine reçoit exactement `demande × durée` par `SupplyMana`.
- **Disjoncteur** : `ResetBreaker` sur n'importe quel pylône remet en marche tout le réseau. Si la surcharge persiste, il saute de nouveau à la prochaine évaluation. Si deux réseaux fusionnent et que l'un était coupé, le réseau fusionné est coupé.

### Intégration avec le stockage des machines (tier 1)
Le réseau **n'ajoute pas un second modèle de consommation** : il recharge le stockage existant.
- `BP_BaseFactory` implémente `IManaConsumer` :
  - `GetManaDemandPerSecond` renvoie `ManaDemandPerSecond` (nouvelle variable, défaut 20) si `bRequiresMana` est vrai et `ManaStorage < MaxManaStorage`, sinon 0 ;
  - `SupplyMana(Amount)` appelle `ReceiveMana(Amount)` (déjà plafonné et déjà relance le craft, ADR-035).
- Une machine pleine ne charge donc pas le réseau, et une machine qui travaille redemande en continu : c'est la « consommation continue » du GDD.
- La machine s'enregistre à `BeginPlay` et se désenregistre à `EndPlay`.
- Le générateur de fortune du tier 1 (ADR-026, 038) reste inchangé.

## Conséquences
- **Nouvelles classes C++** : il faut fermer l'éditeur, recompiler (Development Editor) et rouvrir. Live Coding ne suffit pas.
- Un réseau sans générateur saute dès qu'une machine demande du mana (règle du GDD appliquée telle quelle).
- Pas de stockage dans le réseau : l'accumulateur (V07) s'ajoutera en ajoutant un stock au calcul d'équilibre (production + stock disponible ≥ demande). L'interrupteur (V08) sera une arête du graphe qu'on peut ouvrir.
- La précision de portée est en distance 3D entre origines d'acteurs.

## Réalisation
- `Source/RunicFactory/Public/ManaNetwork.h` et `Source/RunicFactory/Private/ManaNetwork.cpp` créés (ASCII, CRLF). `RunicFactory.Build.cs` n'a pas besoin de modification.
- **Blueprint (à faire après compilation)** :
  1. `BP_ManaPylon` (enfant de `AManaPylon`) : mesh du poteau, matériau violet `M_ManaLink` (émissif), matériau rouge/gris pour l'état coupé, `E` = `ResetBreaker` plus panneau d'état.
  2. `BP_ManaGenerator` (enfant de `AManaGenerator`) provisoire.
  3. `BP_BaseFactory` : interface `ManaConsumer`, variable `ManaDemandPerSecond`, enregistrement au BeginPlay et à l'EndPlay.
  4. Entrées `DT_Items` pour le pylône et le générateur, pour les placer depuis le menu B (ADR-047).
