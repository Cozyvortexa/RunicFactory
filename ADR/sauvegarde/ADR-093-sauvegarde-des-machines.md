# ADR-093 — Sauvegarde des machines et du coffre

- **Statut** : implémenté (non testé en jeu) ; le coffre est sauvegardé depuis la Réalisation 2
- **Date** : 2026-12-12
- **Fonctionnalité** : sauvegarde (`ADR/sauvegarde/`)
- **Tâches roadmap** : M25
- **Complète** : ADR-091

## Contexte
ADR-091 a posé le socle C++ (`ISaveableActor`, `URunicSaveSubsystem`, `URunicSaveLibrary`). Ce document couvre l'étape 2 pour la famille des machines : `BP_BaseFactory`, `BP_IO_Factory`, `BP_Extractor` (et leurs enfants Furnace, Forge, Sawmill) et le coffre `BP_BasicStorage`. Le BeginPlay d'un acteur recréé s'exécute avant `ApplySaveData` : celui-ci doit écraser les valeurs initiales.

## Décision
Chaque classe ajoute l'interface `SaveableActor` (Class Settings > Interfaces ; les enfants la reçoivent de `BP_BaseFactory`) et implémente `GetSaveData` / `ApplySaveData`. Clés courtes et stables (toutes en texte, valeur absente = valeur par défaut).

| Classe | Clé | Contenu |
|---|---|---|
| `BP_BaseFactory` | `Mana` | `ManaStorage` (`SaveFloat`) |
| `BP_IO_Factory` (+ Forge, Scierie, Fonderie) | `Mana` | idem (écrit directement, voir Réalisation) |
| | `Recipe` | nom de ligne de la recette (`FocusRecipe.ResultName`), informatif |
| | `In` | `InputStorage`, pile `Item:Qté`, vide si case vide |
| | `Out` | `OutputStorage`, pile `Item:Qté`, vide si case vide |
| `BP_Extractor` | `Mana` | `ManaStorage` |
| | `Item` | `Item name` (ressource extraite de l'instance) |
| | `Store` | `InternalStorage`, pile `Item:Qté` |
| `BP_BasicStorage` | `Slots` | 27 cases, texte `Item:Qté;...` (Réalisation 2) |

Au chargement : mana écrasé (défaut = valeur actuelle), `CraftInProgress` = faux, `MachineState` = inactif (`NewEnumerator0`), puis `TryStartCraft` (machines à recette). La recette est redéduite de l'item d'entrée par `Set focus recipe` (c'est ainsi que le jeu la choisit), donc `Recipe` n'est pas relue.

## Réalisation
- `BP_BaseFactory` : interface ajoutée ; `GetSaveData` (MakeMap `Mana`) ; événement `ApplySaveData` (mana, état inactif, `TryStartCraft`). Deux fonctions publiques d'aide : `SlotToText(Slot) -> Text` (pure) et `TextToSlot(Text) -> Slot, Valid` (lit `DT_Items` pour reconstruire l'`ItemBase`).
- `BP_IO_Factory` : `GetSaveData` surchargé (Mana, Recipe, In, Out) et événement `ApplySaveData` surchargé : `TextToSlot` sur `In` et `Out`, mana, état inactif, `Set focus recipe` si l'entrée est valide, puis `TryStartCraft`.
- `BP_Extractor` : `GetSaveData` surchargé (Mana, Item, Store) et `ApplySaveData` (Store via `TextToSlot`, Item, mana, état inactif).
- Écart avec la demande : l'outil d'édition ne sait pas créer de nœud « Appeler la fonction parent » sur une fonction d'interface ; les enfants écrivent donc eux-mêmes la clé `Mana` au lieu d'appeler le parent. Ils n'appellent pas non plus `SlotToText` (non `const`, refusé dans une fonction const) : la conversion pile -> texte est dupliquée dans le graphe.
- Widget : `FactoryWidget` n'est créé qu'à l'interaction du joueur (`InitFactoryWidget`) ; un acteur recréé n'en a pas, il n'y a donc rien à rafraîchir. À vérifier en jeu qu'un widget ouvert pendant un chargement ne reste pas affiché.
- Les quatre Blueprints compilent sans erreur et sont sauvegardés (dossier `Factory` : 7 compilés, 0 échec).

## Réalisation 2 (2026-12-12)
- `BP_BasicStorage` : `GetSaveData` = `Clear(SaveBuf)` puis `Add(SaveBuf, "Slots", URunicSaveLibrary::SaveInventoryToText(Inventory))` ; la map `SaveBuf` (variable `Map<Name,String>`, même pattern que `BP_ManaGenerator`) est renvoyée dans `OutValues`.
- Événement `ApplySaveData` : si `IsValid(Inventory)` : `Inventory.slotNbr = Slot number`, `Inventory.Init()` (même initialisation que le BeginPlay, idempotente si déjà faite), puis `LoadInventoryFromText(Inventory, FindValue(Values, "Slots", ""))`.
- Le composant `Inventory` est bien un `UInventoryComponent` (`/Script/RunicFactory.InventoryComponent`), type attendu par les helpers.
- Widget : le coffre ne garde pas de référence au widget (créé à `DisplayWidget`), rien à rafraîchir ; `OnInventoryChanged` couvre un widget déjà ouvert.
- Compilé et sauvegardé, 0 erreur, 0 avertissement. Non testé en jeu.
- Reste ouvert : test en jeu (coffre avec piles partielles et slots vides), et la factorisation `SlotToText` / `TextToSlot` (ADR-095).

## Reste à faire
- (Résolu en Réalisation 2) `BP_BasicStorage` : le contenu est sauvegardé via `SaveInventoryToText` / `LoadInventoryFromText`.
- Remplacer la duplication par un appel au parent quand c'est possible, et factoriser `SlotToText` / `TextToSlot` dans une bibliothèque de fonctions.
- Non restauré : `Progress` et `LastUpdateTime` (un craft en cours repart de zéro), `Speed`, `BaseCraftTime` (recalculé par `Set focus recipe`), mana des ports, items en transit sur les ports.
- Test en jeu : poser extracteur - forge - coffre, laisser produire, sauvegarder (`Slot_1`), quitter, charger, comparer `Mana`, `In`, `Out`, `Store` et la reprise de la production.

## Réalisation 3 (2026-12-13)
- Symptôme (F5 puis F9) : la fonderie ne produit plus, mana et réseau corrects, panneau « En cours ».
- Cause : `BP_BaseFactory.TextToSlot` renvoyait, quand le texte est vide (`In`, `Out` ou `Store` d'une case vide), un `Slot` non connecté, donc la structure par défaut avec `isEmpty = false` (item `None`, nombre 0). `Get Item from port` teste `isEmpty` : la case d'entrée étant « non vide » avec un item `None`, un minerai qui arrive par le tapis est comparé à `None`, refusé, et la branche « la case était vide » qui appelle `Set focus recipe` n'est jamais prise. Aucune recette (`FocusRecipe`, `ValidRecipe?`) n'est donc active, et `TryStartCraft` ne démarre rien. L'hypothèse « recette non restaurée » est vraie mais secondaire : la recette est redéduite à l'arrivée du premier objet si la case est réellement vide. Les ports et le tapis ne sont pas en cause.
- Cause secondaire : dans `ApplySaveData` de `BP_IO_Factory`, `Set focus recipe` était appelé sans que `ValidRecipe?` soit mis à jour ; `TryStartCraft` exige `ValidRecipe?` : une fonderie restaurée avec des minerais en entrée ne repartait pas non plus.
- Correctifs : (1) `TextToSlot`, chemin d'échec : le `Slot` renvoyé est une `Make Inventory Slot` avec `isEmpty = true`, nombre 0 (profite aussi à `BP_Extractor.Store`). (2) `ApplySaveData` (`BP_IO_Factory`) : après `Set focus recipe`, `Set ValidRecipe?` = `Succes`, puis `TryStartCraft` ; si l'entrée est vide, `TryStartCraft` est aussi appelé (sans effet), l'état restant inactif. `TryStartCraft` reste relancé à l'arrivée d'objets (`Get item`) et à `ReceiveMana`.
- Non fait : la clé `Recipe` n'est toujours pas relue (`Set focus recipe` déduit la recette de l'item en entrée, sans paramètre) ; une fonction « choisir la recette par nom de ligne » reste à ajouter si une machine peut un jour avoir une recette sélectionnée avec entrée vide.
- `BP_BaseFactory` et `BP_IO_Factory` compilés et sauvegardés, 0 erreur. Non testé en jeu.
- Test : extracteur, tapis, fonderie, laisser produire, F5, détruire les trois, F9 ; vérifier que la fonderie reçoit les minerais et produit (aussi avec l'entrée pleine et avec l'entrée vide).
