# ADR-086 — Débit des convoyeurs : 2 objets/s au tier 1, paliers par tier

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-12
- **Fonctionnalité** : convoyeurs
- **Tâches roadmap** : M11

## Contexte
Le GDD (convoyeurs : « 2 / 4 / 8 objets par seconde aux tiers 1 / 2 / 3 », proposition) demande 2 objets/s au tier 1. L'implémentation donnait environ 4,2 objets/s et n'avait pas de paliers.

Ce qui fixe le débit dans `AABeltConveyor` (lu dans le C++ et dans BP_Belt) :
- les objets avancent de `speed * DeltaTime` par tick, sur la spline ;
- un objet s'arrête à `ItemSpacing` de celui qui le précède (constante `ItemSpacing = 118,6` uu, dans `MoveItemsOnBelt`) ;
- `ReceiveItem` (passage d'un belt au suivant) refuse un objet si un autre est à moins de `ItemSpacing` de l'entrée ;
- `speed` vient de `BP_Belt.BeltSpeed` (défaut 500), copié dans `speed` au BeginPlay (le défaut C++ de 10 est écrasé).

Débit en régime continu = vitesse ÷ espacement = 500 / 118,6 = **4,216 objets/s** (avant). Cible tier 1 : 2 objets/s, donc vitesse = 2 × 118,6 = 237,2 uu/s à espacement égal. `MaxItemNbrOnBelt` (longueur ÷ `MaxItemSize`) est une capacité, pas un débit, et n'est pas modifiée. Un extracteur sort 1 objet/s au plus (ExtractionIntervalSeconds = 1) : le tapis tier 1 n'est donc pas saturé par un seul extracteur.

## Décision
- Le débit est piloté par deux paramètres modifiables : la vitesse et l'espacement. L'espacement devient une propriété (`ItemSpacing`, 118,6 uu par défaut, inchangé) pour garder les items à la même distance visuelle.
- Les paliers sont des données : `TierThroughput` = {2, 4, 8} objets/s (tiers 1/2/3, valeurs GDD, à équilibrer) et `BeltTier` (1 par défaut). `ApplyTierSpeed()` calcule `speed = TierThroughput[BeltTier-1] * ItemSpacing`, appelée au BeginPlay.
- Pour que le tier 1 soit correct dès maintenant, sans attendre la recompilation C++ : `BP_Belt.BeltSpeed` passe de 500 à **237,2** (= 2 × 118,6).

Débit après : 237,2 / 118,6 = **2,0 objets/s** au tier 1 (calcul). Tier 2 : 474,4 uu/s pour 4/s. Tier 3 : 948,8 uu/s pour 8/s.

## Réalisation
- `Source/RunicFactory/Public/ABeltConveyor.h` : ajout de `ItemSpacing`, `BeltTier` (1 à 3), `TierThroughput` (catégorie `Belt|Debit`), de `ApplyTierSpeed()` (BlueprintCallable) et de `GetThroughputPerSecond()` (BlueprintPure, speed / ItemSpacing).
- `Source/RunicFactory/Private/ABeltConveyor.cpp` : suppression de la constante `static constexpr float ItemSpacing` (remplacée par le membre du même nom, donc le virage en L, `ReceiveItem` et l'arrêt derrière l'objet précédent utilisent la même valeur), appel de `ApplyTierSpeed()` à la fin de `BeginPlay`.
- `/Game/Blueprint/BP_Belt` : défaut `BeltSpeed` 500 -> 237,2, compilé et sauvegardé (0 erreur).
- Aucune modification du chargement/déchargement par les ports, de la démolition (ADR-042/045) ni du chemin en L : la logique de déplacement, de transfert et de retrait est inchangée, seules la valeur de vitesse et l'origine de l'espacement changent.
- **C++ à recompiler par le développeur** (header modifié : fermer l'éditeur, recompiler `RunicFactoryEditor`). Fichiers CRLF et ASCII conservés. Avant la recompilation, le comportement 2/s repose uniquement sur `BeltSpeed` = 237,2 ; la constante d'espacement compilée est identique (118,6).

## Reste à faire
- Recompiler le C++, puis tester en jeu : extracteur -> convoyeur -> fonderie, compter les objets qui sortent du bout du tapis sur 30 s (attendu 60 objets pour un tapis saturé, soit 2/s) ; `GetThroughputPerSecond()` doit renvoyer 2,0.
- Un seul extracteur sort 1 objet/s : pour saturer le tapis, mettre deux extracteurs en entrée ou réduire ExtractionIntervalSeconds pour le test.
- Tiers 2 et 3 : `BP_Belt` écrase `speed` avec `BeltSpeed` après le BeginPlay parent. Pour utiliser `BeltTier`, remplacer dans l'EventGraph de BP_Belt le nœud « Set speed (BeltSpeed) » par un appel à `ApplyTierSpeed` (non fait ici, car le nœud n'existe pas avant la recompilation). Il faut aussi des variantes de BP_Belt (ou une variable de tier posée par le GridPlacer) et un déblocage de tier : hors périmètre.
- Valeurs 4 et 8 objets/s à équilibrer (le GDD les donne en proposition). Au-delà de 4/s, vérifier que `ReceiveItem` ne devient pas limitant à une jonction (un tick perdu par transfert).
- Éviter d'augmenter la vitesse sans l'espacement : l'écart visuel reste de 118,6 uu pour tous les tiers.

## Réalisation 2 (2026-12-12)
- C++ recompilé (ABeltConveyor : `ItemSpacing`, `BeltTier`, `TierThroughput`, `ApplyTierSpeed()`, `GetThroughputPerSecond()`). Aucune modification du C++ : `ApplyTierSpeed` calcule `speed = TierThroughput[clamp(BeltTier-1)] * ItemSpacing` = 2 x 118,6 = 237,2 au tier 1, identique à l'ancien réglage.
- `/Game/Blueprint/BP_Belt`, EventGraph : le nœud « Set speed = BeltSpeed » (et son Get BeltSpeed) est remplacé par un appel `ApplyTierSpeed()` (fonction de la classe parent) après `Set BeltSpline`, dans la chaîne BeginPlay -> Parent: BeginPlay -> Set BeltSpline -> ApplyTierSpeed. La vitesse vient donc du tier.
- La variable `BeltSpeed` (défaut 237,2) reste en place mais n'est plus lue : la modifier n'a plus d'effet.
- Valeurs par défaut vérifiées sur le CDO de BP_Belt : `BeltTier` = 1, `ItemSpacing` = 118,6, `TierThroughput` = {2, 4, 8}. BP_Belt compilé et sauvegardé : 0 erreur, 0 avertissement.
- Choix du tier d'un tapis posé : `BeltTier` est `EditAnywhere` (catégorie `Belt|Debit`, 1 à 3) : sélectionner le BP_Belt dans le niveau, onglet Détails, `Belt|Debit` > `BeltTier`. Pour un tapis créé par code (GridPlacer), faire `SetBeltTier` après le spawn et avant le BeginPlay (spawn différé), sinon appeler `ApplyTierSpeed()` après le changement. Ce n'est pas `ExposeOnSpawn`.
- Tests : le débit n'a pas été mesuré en jeu (PIE non lancé). Valeurs attendues : tier 1 = 237,2 uu/s = 2,0 objets/s ; tier 2 = 474,4 uu/s = 4/s ; tier 3 = 948,8 uu/s = 8/s.

## Reste à faire (mis à jour)
- Tester en jeu : `GetThroughputPerSecond()` doit renvoyer 2,0 au tier 1 ; compter 60 objets en 30 s sur un tapis saturé (voir ci-dessus).
- Le GridPlacer ne choisit pas encore le tier à la pose et le déblocage des tiers reste hors périmètre.

## Réalisation 3 (2026-12-12)

Retour du développeur après test en PIE : (a) changer `BeltTier` d'un tapis posé via le panneau Détails pendant le jeu ne change pas la vitesse, puis Unreal plante ; (b) 50 objets en 30 s avec un extracteur à 0,25 s sur un tapis tier 1 (théorie 60).

### Cause du crash (lue dans le log)
- Source : `Saved/Logs/RunicFactory-backup-2026.12.12-14.13.56.log` (le log courant est celui de la session suivante, sans erreur). Il se termine par `EXCEPTION_ACCESS_VIOLATION reading address 0x0000000000000688`, pile : `AABeltConveyor::MoveItemsOnBelt() ABeltConveyor.cpp:130` (appelée depuis `execMoveItemsOnBelt`, donc par le Tick de l'EventGraph de BP_Belt). La ligne 130 est `BeltSpline->GetSplineLength()`.
- Lecture à une petite adresse (0x688) = déréférencement d'un pointeur nul : `BeltSpline` est nul. Je n'ai pas de dossier de crash lu : la pile du log suffit, et le dossier `Saved/Crashes` n'a pas été exploré (pas de date dans les listings).
- Mécanisme (déduit du code et du graphe, pas observé directement) : modifier une propriété d'une instance dans Détails rejoue la construction (`RerunConstructionScripts`). Les composants issus du SCS de BP_Belt (`Spline`, `SplineMesh`, ISM...) sont détruits et recréés. `BeltSpline` n'était renseigné qu'une fois, par `Set BeltSpline = Spline` dans BeginPlay : il pointe ensuite sur l'ancienne spline, détruite, puis nul. Le `Tick` appelle `MoveItemsOnBelt`, qui ne testait rien.
- Le graphe n'est pas en cause : `UserConstructionScript` de BP_Belt est vide (1 nœud) et ne recrée rien lui-même. La spline construite à l'exécution (`CreateBeltFromPath`) n'est pas refaite par un rerun, d'où les traits de debug (`bDebugDrawPath`, qui lisent la variable `Spline`) en vrille avant le crash : la nouvelle spline n'a que ses points par défaut.
- Vitesse inchangée : `ApplyTierSpeed()` n'était appelée qu'au BeginPlay, et un rerun de construction ne rejoue pas BeginPlay.

### Correctifs (C++, à recompiler)
`ABeltConveyor.h` / `.cpp` :
- `SetBeltTier(int32)` (BlueprintCallable, `Belt|Debit`) : clamp 1..3, met à jour `BeltTier`, appelle `ApplyTierSpeed()`.
- `PostEditChangeProperty` (sous `#if WITH_EDITOR`) : si `BeltTier` change, clamp puis `ApplyTierSpeed()` ; idem si `TierThroughput` ou `ItemSpacing` change.
- `EnsureSpline()` (privée) : si `BeltSpline` est invalide, la reprend par `FindComponentByClass<USplineComponent>()` ; renvoie faux sans spline d'au moins 2 points.
- `OnConstruction` : appelle `EnsureSpline()`, donc le pointeur est refait dès que la construction est rejouée.
- `MoveItemsOnBelt` : sort tôt si `itemManager` est invalide ou sans spline utilisable (plus de déréférencement nul). `AddItemOnBelt` : même garde (renvoie faux). `GetItemTransformAtDistance` : renvoie la transform de l'acteur si la spline est invalide. `RemoveItemFromBelt` : garde sur l'index et `itemManager`.
- Inchangés : virage en L, `ReceiveItem`, `TransferItem`, `EndPlay`, ports, démolition. Les fichiers restent ASCII/CRLF.

### Blueprint
Aucune modification de `/Game/Blueprint/BP_Belt` : l'EventGraph (BeginPlay -> Parent -> Set BeltSpline -> ApplyTierSpeed ; Tick -> MoveItemsOnBelt -> TryTransferToNextBelt -> debug) et le construction script vide sont corrects une fois le C++ protégé. Rien à compiler ni sauvegarder côté Blueprint.

### Limite connue
Un rerun de construction en PIE remet la spline du BP à ses points par défaut (le trajet en cases est construit à l'exécution) : le tapis modifié en jeu reste donc géométriquement faux jusqu'à sa repose. Plus de crash, mais changer le tier d'un tapis posé en PIE reste déconseillé ; pour le test, changer `BeltTier` dans l'éditeur avant PIE, ou appeler `SetBeltTier` par Blueprint.

### Écart 50 / 60 objets (explication probable, non mesurée en jeu)
- Le tapis est saturé : l'extracteur à 0,25 s (4/s) dépasse 2/s, c'est la vitesse du tapis qui limite.
- Le premier objet met `longueur / 237,2` s à atteindre le bout (par exemple 600 uu = 2,5 s) : sur une fenêtre de 30 s, on ne compte que ~27,5 s de débit, soit ~55.
- Le déchargement n'est pas continu : l'objet suivant est à 118,6 uu derrière, donc à 0,5 s du bout après retrait de celui de tête ; le port interroge toutes les 0,2 s (timer de PushItem/RemoveLastItem), donc le retrait suivant arrive à 0,6 s : 1/0,6 = 1,67 objet/s, soit 50 objets en 30 s, ce qui correspond à la mesure.
- `AddItemOnBelt` ajoute l'objet à la distance 0 sans tester l'espacement avec le précédent : si le tapis est plein à l'entrée, les objets se superposent brièvement avant d'être espacés par `MoveItemsOnBelt`. Cela n'abaisse pas le débit moyen.
- Débit non modifié : le 2/s du tier 1 est un débit de tapis ; la sortie dépend du rythme d'interrogation du port.

### Reste à faire
- Recompiler le C++ (header modifié : fermer l'éditeur, recompiler `RunicFactoryEditor`).
- Tester : changer `BeltTier` dans Détails avant PIE ; appeler `SetBeltTier(2)` par Blueprint en PIE puis vérifier `GetThroughputPerSecond()` = 4,0 ; vérifier qu'une modification de propriété en PIE ne plante plus.
- Si le 60/30 s est voulu, envisager un retrait de sortie piloté par le tapis (ou un timer de port plus court) plutôt qu'une hausse de vitesse.

## Realisation 4 (2026-12-12)

- Retour du developpeur apres test : le tier superieur accelere bien le tapis ; modifier BeltTier directement dans Details n'a plus fait planter, mais cette valeur ne doit pas etre modifiable ainsi puisqu'on passe par SetBeltTier.
- `BeltTier` passe de `EditAnywhere, BlueprintReadWrite` a `VisibleAnywhere, BlueprintReadOnly` (ABeltConveyor.h) : visible dans Details, modifiable seulement par `SetBeltTier(int32)`.
- Consequence : le C++ doit etre recompile ; le tier d un tapis pose se fixe par un appel a SetBeltTier (ex. au BeginPlay d un enfant ou par le GridPlacer). Choix du tier a la pose : reste a faire.
