# ADR-117 — Générateur de fortune : emplacement réservé au bois et sauvegarde du stock

- Statut : Acceptée (vérifiée par appels de fonctions en Play, à confirmer à la souris)
- Date : 2026-12-16
- Fonctionnalité : générateur de fortune ; sauvegarde
- Tâches roadmap : M16, M25
- Complète : ADR-109, ADR-093, ADR-095

## Contexte
ADR-109 laissait deux points ouverts :
1. L'emplacement du générateur acceptait n'importe quel item ; `SyncFuel` le renvoyait après coup au joueur, ou le gardait si l'inventaire du joueur était plein.
2. Le contenu de l'emplacement n'était pas sauvegardé. `GetSaveData` n'écrivait que `Fuel` et `Burn`, et `FuelWood` est écrasé à chaque Tick par le contenu de l'emplacement : un générateur chargé repartait sans bois.

## Décision
1. Refus avant toute modification d'inventaire, dans `WBP_InventorySlot.HandleDrop`, le seul point d'entrée trouvé pour un dépôt d'un inventaire vers un autre. Un dépôt refusé est marqué traité et ne touche à aucune des deux cases. Pas de C++ : `UInventoryComponent` reste sans filtre.
2. Même mécanisme de sauvegarde que le coffre (ADR-093) : clé `Slots` avec `SaveInventoryToText` / `LoadInventoryFromText`. Aucun changement à `SaveSystem`.

## Réalisation
- `/Game/Widgets/WBP_InventorySlot` : nouvelle fonction `CanAcceptDrop(Op) -> Allowed`, appelée en tête de `HandleDrop`. Règles :
  - cible = inventaire d'un `BP_FortuneGenerator`, source différente : accepté seulement depuis une case d'inventaire (`SourceRole` 0) contenant `Wood` ; une case de machine comme source est refusée ;
  - source = inventaire d'un générateur, case cible occupée par autre chose que `Wood` : refusé (l'échange ferait entrer cet item dans le générateur) ;
  - tous les autres cas : comportement inchangé.
- `/Game/Blueprint/Factory/BP_FortuneGenerator` :
  - `GetSaveData` ajoute `Slots` = `SaveInventoryToText(Inventory)` ;
  - `ApplySaveData`, après `Fuel` et `Burn` : `Inventory.Init` puis `LoadInventoryFromText`. Si la clé `Slots` est absente (ancienne sauvegarde), la valeur par défaut est `Wood:<Fuel>`.
- Le renvoi d'un item non-bois par `SyncFuel` (ADR-109) est conservé comme filet de sécurité.
- Les deux Blueprints compilent sans erreur ni avertissement et sont sauvegardés. Niveau non modifié.

## Vérifications faites
En Play, sur un générateur temporaire, en appelant par Python les fonctions réelles (`CanAcceptDrop`, `HandleDrop`, `GetSaveData`, `ApplySaveData`). Les widgets de test étaient créés hors écran (des « Accessed None » sur `imageSlot` / `TextBox` ont été loggés, leurs sous-widgets n'étant pas construits).

| Cas | Résultat |
|---|---|
| Pierre du joueur vers générateur vide | refusé, pierre inchangée chez le joueur |
| Bois vers générateur vide | accepté |
| Pierre sur générateur contenant du bois (échange) | refusé, les deux cases inchangées |
| Bois du générateur sur une case joueur contenant de la pierre (échange inverse) | refusé, les deux cases inchangées |
| Bois du générateur vers case joueur vide | accepté |
| Bois 5 sur générateur à 7 (fusion) | 12 dans le générateur |
| Bois 50 sur générateur à 80 (fusion partielle) | 100 dans le générateur, 30 restent chez le joueur |
| Bois du générateur sur case joueur de bois (fusion) | 12 chez le joueur |
| Source de rôle 1 (case de machine, simulée) vers générateur | refusé |
| `SaveToSlot` puis stock vidé puis `LoadFromSlot`, 42 bois, slot temporaire | générateur recréé avec 42 bois ; slot temporaire supprimé |
| `ApplySaveData` sans clé `Slots`, `Fuel` = 6 | 6 bois |
| `ApplySaveData` avec `Slots` vide, `Fuel` = 6 | emplacement vide |

L'autosave a été arrêtée pendant la session de test ; aucun slot de sauvegarde du joueur n'a été écrit volontairement.

## Limites
- Non testé avec un vrai glisser-déposer à la souris ni avec F5/F9 au clavier (les fonctions appelées sont celles de ces chemins, mais pas les entrées elles-mêmes). Aucun retour visuel ou sonore lors d'un refus.
- Tapis : sans objet aujourd'hui, le générateur n'a aucun port. Si un port lui est ajouté, ou si un nouveau chemin de dépôt est créé hors de `HandleDrop` (Maj+clic de transfert, « tout déposer »), il faudra y appliquer la même règle.
- Le nom d'item `Wood` est en dur, comme dans `SyncFuel`.
- Une ancienne sauvegarde sans `Slots` recrée `Fuel` bûches : si elle date d'avant ADR-109, c'est l'ancien compteur `FuelWood` qui est converti en items.

## Reste à faire
- Confirmer en jeu à la souris : pierre refusée, bois accepté, puis F5 / F9 avec du bois dans le générateur.
- Mettre à jour la roadmap (M16, M25) et la documentation technique.
