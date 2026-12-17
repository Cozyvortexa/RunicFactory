# ADR-121 — Dépôt inventaire vers coffre sur la case visée : bug déjà corrigé

- Statut : Acceptée, aucune modification (vérifiée par appels de fonctions en Play, à confirmer à la souris)
- Date : 2026-12-16
- Fonctionnalité : inventaire ; coffre (`BP_BasicStorage` / `WBP_StorageWidget`)
- Tâches roadmap : M25
- Complète : ADR-098 (Réalisation 4), ADR-066, ADR-067, ADR-070, ADR-117

## Contexte
Bug connu : une pile glissée de l'inventaire du joueur vers le coffre ignorait la case sous le curseur et remplissait la première case libre.

Cause d'origine, confirmée par la lecture du code : dans `WBP_InventorySlot.HandleDrop`, un dépôt entre deux inventaires différents passait par `UInventoryComponent::TransferSlot`, qui appelle `AddItem` (piles partielles puis premier slot vide), sans index de destination.

Cette cause a déjà été traitée le 2026-12-13 (ADR-098, Réalisation 4), correctif qui n'avait jamais été testé. Dans le graphe actuel, `TransferSlot` n'est plus relié ; la branche inter-inventaires fait `RemoveItemAt(source)` puis `AddItemToSlot(SlotData.SlotIndex)`, avec retour du reste à la source ou échange.

## Décision
Ne rien modifier. Le bug ne se reproduit pas au niveau de `HandleDrop` ; ajouter un second correctif n'aurait fait que toucher un chemin qui fonctionne. `CanAcceptDrop` (ADR-117) reste inchangé.

## Réalisation
Aucun asset, Blueprint, fichier C++ ni niveau modifié. Seul cet ADR est ajouté.

Vérification en Play, sur un coffre temporaire ouvert par sa vraie fonction `DisplayWidget`. `HandleDrop` a été appelé par Python sur les cases réellement affichées par `Storage_TileView` et `Inventory_TileView` (27 + 27 entrées, `SlotIndex` 0 à 26), avec un `BP_InventoryDragOp` construit par le script.

| Cas | Résultat |
|---|---|
| Joueur, Stone 100, vers case 14 vide du coffre | Stone 100 en case 14, case source vide |
| Joueur, Wood 100, vers case 20 du coffre (Wood 5) | 100 en case 20, 5 restent dans la case source |
| Joueur, Plank 100, vers case 20 du coffre (Wood 100) | échange : Plank 100 en case 20, Wood 100 à la source |
| Joueur, IronIngot 100, vers IronIngot 100 (pile pleine) | rien ne bouge |
| Joueur, CopperIngot 30, vers case 25 (CopperIngot 40) | 70 en case 25, case source vide |
| Joueur, IronPlate 100, vers case 26 vide (dernière) | IronPlate 100 en case 26 |
| Joueur, OmniStaff (pile max 1), vers case 3 vide | OmniStaff en case 3 |
| Coffre, Stone 100, vers case 20 vide du joueur | Stone 100 en case 20 du joueur |
| Coffre, IronPlate 100, vers case 4 du joueur (IronIngot 100) | échange |
| Coffre, Wood 98, vers case 2 du joueur (Wood 5) | 100 chez le joueur, 3 restent dans le coffre |
| Joueur, Wood 100, vers case 10 du coffre (Wood 3) | 100 dans le coffre, 3 restent chez le joueur |

Pour les cas 1 à 8, les totaux par item (joueur + coffre) sont identiques avant et après chaque dépôt. Pour les trois derniers, les deux cases concernées conservent les quantités et toutes les autres cases des deux inventaires sont inchangées. Aucune perte ni duplication observée.

L'autosave a été arrêtée pendant le test. `Manuel.sav` et `Autosave_0.sav` ont la même taille et la même date de modification avant et après. Play est arrêté.

## Limites
- Non testé avec un vrai glisser-déposer à la souris. En particulier, `WBP_StorageWidget.OnDrop` (choix de la case sous le curseur par `Is Under Location`) a été relu mais pas exécuté : en session pilotée par script, les géométries Slate valaient 0, le test de position n'était donc pas possible.
- Maj + glisser entre deux inventaires non testé (par lecture : pas de division, la pile entière est traitée).
- Cases de machine et générateur de fortune non retestés (rien n'a été modifié).
- Une première session Play s'est arrêtée seule entre deux appels, avant tout test de dépôt. Cause non recherchée ; la seconde session est allée au bout.

## Reste à faire
- Confirmer en jeu à la souris : case vide au milieu du coffre, même item partiel, item différent. Puis clore le point dans la roadmap (M25).
- Si une pile part encore dans la première case libre à la souris, chercher en amont de `HandleDrop` (`WBP_StorageWidget.OnDrop`, géométrie des entrées), pas dans la logique de transfert.
- Facultatif : supprimer le nœud `TransferSlot` orphelin de `HandleDrop`.
