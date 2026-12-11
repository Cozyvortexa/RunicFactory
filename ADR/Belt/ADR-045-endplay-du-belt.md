# ADR-045 — EndPlay du belt : retrait des items affichés

- **Statut** : écrit, à compiler (éditeur fermé)
- **Date** : 2026-12-10
- **Fonctionnalité** : belt (`ADR/Belt/`)
- **Tâches roadmap** : M08, M11
- **Complète** : ADR-042

## Contexte

Les items sur un tapis ne sont pas des composants du belt : `AABeltConveyor` les ajoute au subsystem `UItemManager`, qui les dessine en instances d'`InstancedStaticMeshComponent` portées par son propre acteur conteneur. Détruire un belt ne retirait donc pas ces instances : en jeu, une pierre restait affichée à l'endroit d'un belt démoli.

ADR-042 vide le belt dans `BPC_GridPlacer.RefundBuilding` (les items sont rendus au joueur), mais seulement pour une démolition par la touche de démolition. Toute autre destruction (code, futur système, `Destroy` depuis un autre Blueprint) laisserait encore des items fantômes.

## Décision

`AABeltConveyor` surcharge `EndPlay` :
- pour chaque item encore sur le tapis, `itemManager->RemoveItem(mesh, itemID)` retire son instance visuelle ;
- les tableaux internes (`itemsOnBelt`, `ItemIndexToItem`) sont vidés ;
- en fin de monde (`EndPlayInEditor`, `LevelTransition`, `Quit`), rien n'est retiré : l'ItemManager est désinitialisé et détruit lui-même son acteur conteneur.

`EndPlay` ne rend rien au joueur : le remboursement reste le rôle de `RefundBuilding` (ADR-042), qui vide le belt avant sa destruction. `EndPlay` est le filet de sécurité visuel.

## Conséquences

- Plus aucun item fantôme après la destruction d'un belt, quelle qu'en soit la cause.
- Les items transférés vers un autre belt (`TransferItem`) ne sont plus dans `itemsOnBelt` et ne sont pas touchés.
- Changement de header (`ABeltConveyor.h`) : Live Coding ne suffit pas. Il faut fermer l'éditeur et recompiler la cible `RunicFactoryEditor` depuis Visual Studio (ou rouvrir le `.uproject` et accepter la recompilation).

## Réalisation

- `ABeltConveyor.h` : déclaration `virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;` sous `BeginPlay`.
- `ABeltConveyor.cpp` : implémentation décrite ci-dessus, appel à `Super::EndPlay` en dernier.
- Non compilé à l'écriture : l'éditeur était ouvert.
- Remarque hors périmètre : `UItemManager::RemoveItem` lit `InstanceIndexToItemId[lastIndex]` avec l'opérateur `[]`, qui plante si la clé manque. Les correspondances sont tenues à jour par la même fonction, donc ce cas ne devrait pas arriver, mais un `Find` serait plus sûr.
