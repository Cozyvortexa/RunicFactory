# ADR-038 — Choix automatique de la machine cible du générateur de fortune

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : générateur de fortune (`ADR/generateur-de-fortune/`)
- **Tâches roadmap** : M16
- **Complète** : ADR-026, ADR-030

## Contexte

`BP_FortuneGenerator` (ADR-026) brûle du bois (`FuelWood`, max 10, `SecondsPerWood` = 10 s par bûche) et envoie `ManaPerSecond` (10) × DeltaSeconds de mana par tick à `TargetMachine` via `ReceiveMana` de `BP_BaseFactory`. Le chargement du bois passe par `Interact` → `LoadWoodFrom(Player)` (ADR-030). Le générateur est posable via `DT_Items` (ADR-027), mais `TargetMachine` devait être renseignée à la main dans l'éditeur : un générateur posé en jeu n'avait donc aucune cible. De plus, la boucle de Tick consommait une bûche dès que `BurnTimeLeft <= 0`, même sans cible valide (le mana était alors perdu).

`BP_FortuneGenerator` hérite directement d'`Actor` (pas de `BP_BaseFactory`) : il ne peut donc pas se trouver lui-même comme cible.

## Décision

1. Nouvelle variable éditable `TargetSearchRadius` (float, catégorie Mana, défaut **1000 uu**). La grille de construction (`BP_BuildGrid`, `CellSize` = 100) donne donc un rayon d'environ **10 cases**.
2. Nouvelle fonction `FindTargetMachine` :
   - si `TargetMachine` est valide → rien (une cible réglée à la main ou déjà trouvée est conservée) ;
   - sinon → `GetAllActorsOfClass(BP_BaseFactory)` → `FindNearestActor(GetActorLocation, liste)` → si `Distance <= TargetSearchRadius` → `Cast To BP_BaseFactory` → `Set TargetMachine`.
3. Appels :
   - `Event BeginPlay` → `FindTargetMachine` ;
   - `Event Tick` → `FindTargetMachine` → `Branch(IsValid(TargetMachine))` → **vrai** : boucle existante inchangée (combustion, puis `ReceiveMana`) ; **faux** : rien.
4. La logique de remplissage n'est pas modifiée : quand la machine est pleine (`ManaStorage >= MaxManaStorage`), c'est `ReceiveMana` de `BP_BaseFactory` qui décide, comme avant.

## Conséquences

- Un générateur posé en jeu alimente sans réglage la `BP_BaseFactory` la plus proche dans un rayon de 10 cases.
- **Sans cible, aucun bois n'est consommé** : la garde est placée avant toute la boucle de combustion, donc le minuteur `BurnTimeLeft` se met aussi en pause (une bûche entamée reprend quand une cible apparaît).
- Une cible détruite (démolition) devient invalide ; une nouvelle recherche est faite au tick suivant.
- La cible n'est **pas** réévaluée tant qu'elle reste valide : si une machine plus proche est posée ensuite, ou si la cible est pleine, le générateur ne bascule pas vers une autre machine. Le bois continue de brûler vers une machine pleine (comportement existant conservé).
- Tant qu'aucune cible n'est trouvée, `GetAllActorsOfClass` est appelé à chaque tick. Coût acceptable avec peu de machines ; à remplacer par un minuteur (par ex. toutes les 0,5 s) si le nombre d'acteurs grandit.
- La distance est mesurée en 3D de centre à centre (`GetActorLocation`), pas en cases de grille ni par rapport aux bords de l'emprise.
- Une `TargetMachine` réglée à la main au-delà du rayon reste prioritaire.

## Réalisation

- `/Game/Blueprint/Factory/BP_FortuneGenerator` :
  - variable `TargetSearchRadius` (float, public, Mana, 1000) ;
  - fonction `FindTargetMachine` (12 nœuds : Is Valid, Branch, Get All Actors Of Class [BP_BaseFactory], Get Actor Location, Find Nearest Actor, float <= float, Branch, Cast To BP_BaseFactory, Set TargetMachine) ;
  - EventGraph : `BeginPlay` → `FindTargetMachine` ; `Tick` → `FindTargetMachine` → `Branch(IsValid(TargetMachine))` → ancien premier Branch (`BurnTimeLeft <= 0`).
- Compilé sans erreur ni avertissement (`UpToDate`) et sauvegardé.
- Aucun autre asset modifié. Non testé en jeu (pas de Play In Editor), générateur toujours non posé dans le niveau.
