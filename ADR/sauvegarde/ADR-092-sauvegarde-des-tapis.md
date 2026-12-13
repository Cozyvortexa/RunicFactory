# ADR-092 — Sauvegarde des tapis

- **Statut** : implémenté (non compilé, non testé)
- **Date** : 2026-12-12
- **Fonctionnalité** : sauvegarde (`ADR/sauvegarde/`)
- **Tâches roadmap** : M25
- **Complète** : ADR-091

## Contexte
ADR-091 recommandait d'implémenter `ISaveableActor` en C++ dans `AABeltConveyor`, car les objets du tapis (`itemsOnBelt`, `ItemIndexToItem`) sont privés. `FBeltItem` ne contient que `mesh`, `itemID` (instance dans l'`UItemManager`) et `distance` ; le `FItemBase` correspondant est dans `ItemIndexToItem`.

Lecture de `BP_Belt` (parent `ABeltConveyor`, `BP_Belt_Tier2/3` en héritent) : aucune interface n'y est ajoutée, donc rien ne masque l'implémentation C++ (une interface C++ héritée est vue par `ImplementsInterface`). Constat important : le chemin n'est **pas** recalculé au BeginPlay. La spline et les ports sont construits par `CreateBeltFromPath` / `CreateBelt`, et `NextBelt` est posé par `ConnectToBelt(OtherBelt)` ; `TryTransferToNextBelt` (Blueprint) appelle ensuite `TransferItem` / `ReceiveItem` (C++). Il n'existe pas de routine C++ de recherche de voisin. Au BeginPlay, le C++ ne fait que retrouver `itemManager` et appeler `ApplyTierSpeed`.

## Décision
`AABeltConveyor` hérite de `ISaveableActor` (en plus d'`AActor`) et surcharge `GetSaveData_Implementation` (const) et `ApplySaveData_Implementation`. `OnBeforeSave` et `OnAfterLoad` ne sont pas surchargés (inutiles : rien à figer, et le voisin ne se retrouve pas en C++).

Clés sauvegardées (`TMap<FName,FString>`) :
- `Tier` : `BeltTier`.
- `ItemCount` et `Item.<i>` = `distance|nomItem|cheminMesh|typeItem|tailleStack|cheminIcone` (le mesh est rechargé par `LoadObject`, car il n'y a pas de table d'items en C++ ; les autres champs de `FItemBase` sont ceux utiles au transfert).
- `SplineCount` et `Spline.<p>` = `position|tangenteArrivée|tangenteDépart|type`, en espace monde : sans cela un tapis recréé par `SpawnActor` n'aurait pas de chemin, donc aucun objet ne pourrait être replacé (ADR-091, question 1 : on sauvegarde la spline).

Ne sont pas sauvegardés : `itemID` (réattribués par l'`ItemManager`), `speed` (recalculée par le tier), ports, `NextBelt`, `PathCenters`, visuels de tuyaux.

### Retrouver le tapis suivant après chargement
Le C++ ne le retrouve pas. La liaison reste la routine Blueprint existante `ConnectToBelt(OtherBelt)` (qui pose `NextBelt`), ensuite utilisée par `TryTransferToNextBelt`. Après chargement, il faut la rejouer : soit depuis l'`OnAfterLoad` Blueprint de `BP_Belt` (tous les acteurs existent alors) en cherchant le tapis dont l'entrée coïncide avec la sortie de celui-ci, soit en sauvegardant le `SaveId` du voisin (`GetSaveIdOf(NextBelt)` puis `FindActorBySaveId`). Voir « Reste à faire ».

## Réalisation
- `ABeltConveyor.h` : `#include "SaveSystem.h"` après `ItemManager.h` (avant `.generated.h`), `public ISaveableActor`, deux déclarations `virtual ... _Implementation(...) override` aux signatures exactes de `SaveSystem.h` (`GetSaveData` const).
- `ApplySaveData_Implementation` : reprend `itemManager` si besoin ; `SetBeltTier(Tier)` ; vide les objets par `RemoveItemFromBelt` (retire l'instance mesh de l'`ItemManager`, pas de fuite) puis `Empty()` des deux tableaux ; reconstruit la spline (`ClearSplinePoints`, `AddSplinePoint`, tangentes, type, `UpdateSpline`) ; puis pour chaque objet appelle `AddItemOnBelt` (même méthode que le jeu), fixe `distance` (bornée à la longueur de la spline) et place l'instance avec `MoveItem`. Gardes `IsValid` sur `itemManager` et `BeltSpline` (`EnsureSpline`). Un objet sans mesh ou refusé (`MaxItemNbrOnBelt`) est ignoré avec un avertissement `LogTemp`.
- `EndPlay`, virage en L (spline à plus de 2 points), ports et `TransferItem` / `ReceiveItem` sont inchangés.
- Fichiers ASCII/CRLF conservés, aucune nouvelle dépendance de module.

## Reste à faire
- Compiler et tester : poser un tapis chargé d'objets, sauvegarder, charger, vérifier distances, visuels et débit par tier.
- Rejouer `ConnectToBelt` après chargement (voir ci-dessus) ; vérifier que `MaxItemNbrOnBelt` est déjà réglé par le Blueprint quand `ApplySaveData` s'exécute (sinon les objets sont refusés).
- Le Blueprint doit reconstruire les visuels (`BuildPipeVisuals`, `SplineMesh`, supports) et les ports (`InputPort` / `OutputPort`, ADR-041) à partir de la spline restaurée : à brancher dans l'`OnAfterLoad` de `BP_Belt`, ou de préférence rejouer `CreateBeltFromPath` avec `PathCenters` (variable Blueprint, non lue en C++).
- Les objets d'un tapis rechargé n'ont que les champs de `FItemBase` listés ci-dessus ; une table d'items (`DT_Items`) permettrait de les reconstruire par nom.

## Realisation 2 (2026-12-12) : OnAfterLoad Blueprint de BP_Belt
Analyse de `BP_Belt` (parent `ABeltConveyor`) : `CreateBeltFromPath(InPort, OutPort, CellCenters)` memorise `PathCenters`, calcule `InputPos` / `OutputPos` (port, sinon centre de case +55 en Z), reconstruit la spline (point 0 = `InputPos`, un point par centre de case a la hauteur de `InputPos`, dernier point = `OutputPos`), puis `SetMaxItemNbrOnBelt` et `BuildPipeVisuals`. `ConnectToBelt(OtherBelt)` pose `NextBelt`, deplace le dernier point de spline sur le point 0 du voisin, calcule `EndPortDir` / `StartPortDir` (a partir de `PathCenters` des deux tapis), `bSkipStartSupport` du voisin, puis rejoue `BuildPipeVisuals` sur les deux tapis. `BuildPipeVisuals` lit `PathCenters`, `InputPos`, `OutputPos`, `StartPortDir`, `EndPortDir`, `bSkipStartSupport` et remplit `ISM_PipeStraight` / `ISM_PipeElbow` / `ISM_PipeSupport`. Variables non sauvegardees : `PathCenters`, `InputPos`, `OutputPos`, `StartPortDir`, `EndPortDir`, `bSkipStartSupport`, `NextBelt`, `InputPort`, `OutputPort`, `ValidOutput`.

Ajoute dans `/Game/Blueprint/BP_Belt` (compile sans erreur, sauvegarde ; `BP_Belt_Tier2/3` compiles sans erreur) :
- fonction `RestorePathFromSpline` (idempotente) : si la spline a au moins 2 points, `InputPos` = point 0 et `OutputPos` = dernier point (monde) ; si `PathCenters` est vide et la spline a au moins 3 points, `PathCenters` = points 1 a N-2 (monde).
- evenement `OnAfterLoad` (interface `SaveableActor`, evenement de l'EventGraph) : appelle `RestorePathFromSpline` ; si `NextBelt` est deja valide (pas de double connexion) saute la recherche ; sinon `GetAllActorsOfClass(BP_Belt)` (inclut Tier2/3), pour chaque tapis valide et different de `self` dont le point 0 de spline est a moins de 10 uu du dernier point de spline de ce tapis : `RestorePathFromSpline` sur le voisin (son `OnAfterLoad` n'est pas forcement passe), `ConnectToBelt(voisin)` puis arret de la boucle (`ForEachLoopWithBreak`). A la fin (liaison trouvee ou non) : `SetMaxItemNbrOnBelt` puis `BuildPipeVisuals`.
- Piege rencontre : `implement_interface` sur `SaveableActor` cree un graphe `GetSaveData` vide qui masquerait l'implementation C++ (plus aucune donnee sauvegardee). Il a ete supprime (`remove_function`) ; l'evenement `OnAfterLoad` a ete cree via un noeud `K2Node_Event` avec `memberClass` = `/Script/RunicFactory.SaveableActor`, sans ajouter l'interface. A ne jamais refaire.

Limites connues (non testees) :
- Hauteur Z : les points de spline du milieu portent le Z de `InputPos`, pas celui des centres de case d'origine ; `PathCenters` reconstruit peut donc differer en Z de l'original (decalage jusqu'a 55 uu possible), ce qui decale d'autant les tuyaux de `BuildPipeVisuals` (`cz + 49.5`). Donnee a sauvegarder en plus si c'est visible : `PathCenters` (tableau de Vector, ou au minimum le Z du chemin).
- `InputPort` / `OutputPort` / `ValidOutput` ne sont pas restaures (acteurs machines) ; si un code lit ces ports apres chargement, il faut sauvegarder le `SaveId` des ports (`FindActorBySaveId`) ou reposer les liens depuis les machines.
- `MaxItemNbrOnBelt` est regle apres `ApplySaveData` : les objets refuses par `AddItemOnBelt` (valeur C++ par defaut 1) sont perdus ; il faut soit appeler `SetMaxItemNbrOnBelt` avant les objets, soit un point d'entree C++ (`OnAfterLoad_Implementation` ou ordre d'`ApplySaveData`) : non fait (pas d'edition C++). Piste : sauvegarder `MaxItemNbrOnBelt` dans le C++ ou ne placer les objets qu'apres le Blueprint.
- Les virages passes par `ConnectToBelt` : la direction de port est recalculee, aucune donnee de direction n'est lue sur disque.

Test : poser 2 tapis relies (virage inclus) charges d'objets, sauvegarder, quitter, charger ; verifier tuyaux/coudes/supports, `NextBelt` (Details ou debug) et le transfert d'objets de l'un a l'autre ; verifier le journal (pas de `Accessed None`).

## Realisation 3 (2026-12-13) : tapis qui se teleportent, objets immobiles, ports perdus
Test F5 puis F9 : les tapis se teleportent, le transfert ne se fait plus, les ressources restent immobiles en l'air.

Causes trouvees (lecture du C++ et des graphes de `BP_Belt`) :
1. Teleportation des tuyaux : `RestorePathFromSpline` lisait les points de spline en espace **Local** puis les rangeait dans `InputPos`, `OutputPos` et `PathCenters`, que `BuildPipeVisuals` (et `CreateBeltFromPath`, qui travaille en monde et place l'acteur sur `InputPos`) traitent en espace **monde**. Les tuyaux etaient donc reconstruits autour de l'origine du monde, alors que les objets (C++, `ESplineCoordinateSpace::World`) restaient a leur place. Le Z des centres de case etait aussi perdu (le chemin etait rebati a la hauteur de `InputPos`).
2. Plus de tapis suivant : dans `OnAfterLoad`, le test de voisinage comparait le point 0 du voisin et le dernier point du tapis en espace **Local** (chacun relatif a son acteur) : distance jamais < 10 uu, donc `ConnectToBelt` n'etait jamais appele, `NextBelt` restait nul et `TryTransferToNextBelt` ne faisait rien. Le dernier objet restait bloque en bout de tapis (`itemIndexToAchieveTheEnd`), les suivants s'empilaient derriere lui.
3. Ports perdus : `BP_BasePort` memorise le tapis (`Belt`, `LinkIsValid`) via `OnPortLinked(Rail)`, appele a la pose par `CreateBeltFromPath`. Les ports sont recrees par leurs machines au chargement, donc sans lien : `TryPullItem` (tapis vers machine) et la prise d'objets du port ne voyaient plus de tapis. `InputPort`, `OutputPort` et `ValidOutput` du tapis etaient aussi vides.

Correctifs :
- C++ (`ABeltConveyor.cpp`, recompilation necessaire) : `GetSaveData` / `ApplySaveData` sauvegardent et restaurent, par reflexion (`FindPropertyByName`, aucun changement de `.h`), les variables Blueprint `PathCenters` (`PathCount`, `Path.<i>`), `InputPos`, `OutputPos`, `StartPortDir`, `EndPortDir`, `bSkipStartSupport`, `ValidOutput`. Cle absente (ancienne sauvegarde) : rien n'est ecrit et `RestorePathFromSpline` reconstruit comme avant. Noms de variables inchanges (l'agent grille lit toujours `PathCenters`, `InputPos`, `OutputPos`).
- `BP_Belt.RestorePathFromSpline` : lectures en espace **World** ; ne s'execute plus que si `InputPos` est nul (donnees non restaurees par le C++), pour ne pas ecraser les valeurs exactes.
- `BP_Belt.OnAfterLoad` : test de voisinage en **World**.
- Nouvelle fonction `BP_Belt.RelinkPorts`, appelee dans `OnAfterLoad` apres `RestorePathFromSpline` et avant la recherche du voisin : `GetAllActorsOfClass(BP_BasePort)` ; un port a moins de 5 uu de `InputPos` devient `InputPort`, un port a moins de 5 uu de `OutputPos` devient `OutputPort` et `ValidOutput` passe a vrai ; dans les deux cas `OnPortLinked(Rail = self)` (interface `BPI_Port`) est rejoue, comme a la pose. Les machines existent toutes a ce stade (`OnAfterLoad` est appele apres tous les `SpawnActor`) et ont recree leurs ports dans leur `BeginPlay`.
- `BP_Belt` compile (0 erreur) et sauvegarde ; `BP_Belt_Tier2/3` heritent.

Reste a verifier en jeu : un port qui serait a moins de 5 uu d'un point de tapis sans lui etre lie (peu probable) ; que `BP_Belt_Tier2/3` n'ecrasent pas `Tick` sans appeler le parent ; la liaison port-machine apres chargement si les ports portent d'autres etats (`LinkIsValid` est repose par `OnPortLinked`).

Test : poser extracteur - 2 tapis (un virage) - fonderie, laisser des objets sur les tapis, F5, F9. Verifier : tuyaux et coudes exactement a leur place, objets qui avancent, passage d'un tapis a l'autre, entree dans la fonderie, pas d'`Accessed None` dans le journal. Recompiler le C++ avant (Live Coding ou fermeture de l'editeur).
