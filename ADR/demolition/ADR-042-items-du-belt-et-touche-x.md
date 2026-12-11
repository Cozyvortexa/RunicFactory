# ADR-042 — Rendre les items d'un belt démoli et passer la démolition sur X

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : démolition (`ADR/demolition/`)
- **Tâches roadmap** : M08
- **Complète** : ADR-036, ADR-039

## Contexte

- Les items transportés par un tapis ne sont pas des acteurs du belt : ce sont des instances d'InstancedStaticMesh gérées par le subsystem C++ `UItemManager`. Quand `BPC_GridPlacer.RemoveTargeted` détruit un `BP_Belt` (enfant de `AABeltConveyor`), ces instances restent affichées. En jeu, on a vu une pierre rester à l'endroit du belt démoli.
- `AABeltConveyor` expose en BlueprintCallable `GetItemFromBelt(itemIndex, outItem) -> bool` (faux si l'index est hors limites) et `RemoveItemFromBelt(index)`. Cette dernière retire l'item et son instance visuelle via l'ItemManager, avec un RemoveAtSwap. Il n'y a pas de fonction de comptage.
- `RefundBuilding(Target)` (ADR-036/039) rend l'item du bâtiment avec `GiveOrDrop(Slot, Location)`, puis le contenu des inventaires de la machine. `RemoveTargeted` appelle `RefundBuilding` puis `RemoveActor` sans condition : la destruction suit toujours le remboursement.
- Il restait dans `RefundBuilding` des nœuds orphelins de l'ancien `AddItem` direct (ADR-039) : `AddItem`, `Get HotBar_storage`, `Cast To BP_FirstPersonCharacter`, `Get Owner`, plus un Return Node relié seulement à `AddItem`.
- Le GDD prévoit la touche X pour la démolition. `IA_RemoveBuilding` était sur F dans `IMC_Default`.

## Décision

1. **Vider le belt avant la destruction**, au début de `RefundBuilding` :
   `Entry → Cast To ABeltConveyor(Target)`
   - succès : `Set BeltDrainGuardTemp = 0` → `While Loop (Condition : BeltDrainGuardTemp < 200)`
     - LoopBody : `GetItemFromBelt(0)` → `Branch(ReturnValue)`
       - vrai : `Make Inventory Slot (item = outItem, number = 1, isEmpty = false)` → `Set RefundSlotTemp` → `GiveOrDrop(RefundSlotTemp, GetActorLocation(Target))` → `RemoveItemFromBelt(0)` → `BeltDrainGuardTemp += 1`
       - faux (belt vide) : `Set BeltDrainGuardTemp = 200`, ce qui fait sortir de la boucle
     - Completed : reprise du flux existant (`Set RefundCountTemp` → remboursement du bâtiment → inventaires)
   - échec du cast : flux existant inchangé.
   Comme `GetItemFromBelt` n'est pas pure, elle ne peut pas servir directement de condition au While Loop. La condition porte donc sur le compteur de sécurité (200 itérations au maximum), et l'état « belt vide » force le compteur à 200. On lit toujours l'index 0 parce que `RemoveItemFromBelt` fait un RemoveAtSwap. Les items rendus passent par `GiveOrDrop`, donc par `AddItem`, qui les regroupe en piles. Le surplus tombe au sol dans une caisse.
   Le drain est placé au début de la fonction, et non avant le Return final, pour s'exécuter sur les deux chemins de sortie, y compris celui où aucune ligne de DT_Items ne correspond.
2. **Nettoyage ADR-039** : suppression de `AddItem`, `Get HotBar_storage`, `Cast To BP_FirstPersonCharacter` et `Get Owner`, qui étaient orphelins.
3. **Touche de démolition** : dans `IMC_Default`, le mapping de `IA_RemoveBuilding` passe de F à X. Aucune autre action n'utilisait X, et F n'était utilisée que par cette action.

## Conséquences

- Démolir un belt rend ses items au joueur (hotbar via AddItem, empilés) ou les dépose au sol. Les instances visuelles sont retirées par `RemoveItemFromBelt`, donc plus d'item fantôme.
- Un belt qui contiendrait plus de 200 items n'en rendrait que 200. Les autres resteraient affichés, ce qui est jugé improbable.
- Ce correctif ne couvre que la démolition qui passe par `RefundBuilding`. Toute autre destruction d'un belt (code, ancien chemin, fin de niveau, etc.) laisserait encore des instances orphelines. **Une protection C++ serait plus robuste pour tous les cas de destruction** : surcharger `EndPlay` de `AABeltConveyor` pour retirer ses instances de l'`UItemManager`. Elle demande une recompilation C++ : **proposée, non faite**.
- La démolition se fait maintenant avec X. F est libre dans `IMC_Default`. Les éventuels textes d'aide ou widgets qui affichent « F » restent à vérifier.
- Le Return Node orphelin (`bRefunded` sans exec, laissé par l'ancien AddItem) n'a pas pu être supprimé : l'outil protège les nœuds résultat de fonction (PROTECTED_NODE). Il est inoffensif, mais il faut le supprimer à la main dans l'éditeur.

## Réalisation

- `/Game/Blueprint/Grid/BPC_GridPlacer`, fonction `RefundBuilding` :
  - nouvelle variable `BeltDrainGuardTemp` (int, catégorie Placement) ; réutilisation de `RefundSlotTemp` ;
  - nœuds ajoutés : Cast To ABeltConveyor, While Loop, GetItemFromBelt, Branch, Make Inventory Slot, Set RefundSlotTemp, GiveOrDrop, RemoveItemFromBelt, Set/Get BeltDrainGuardTemp, `int < int`, `int + int` ; le Get Actor Location existant est réutilisé pour la position ;
  - 4 nœuds orphelins supprimés ;
  - compilé (UpToDate, 0 erreur, 0 avertissement) et sauvegardé.
- `/Game/Input/IMC_Default` : `IA_RemoveBuilding` F → X (déplacement du mapping, sans trigger ni modifier), sauvegardé ; 37 mappings, vérifiés après coup.
- `BP_BasePort`, `BP_InputPort` et `BP_OutputPort` n'ont pas été touchés. Aucun C++ modifié.
- Non testé en jeu (PIE).
