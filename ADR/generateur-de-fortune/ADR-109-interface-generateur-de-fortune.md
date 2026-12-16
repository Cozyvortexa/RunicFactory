# ADR-109 — Interface du générateur de fortune : emplacement de bois, interface du coffre réutilisée

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-16
- **Fonctionnalité** : générateur de fortune (`ADR/generateur-de-fortune/`)
- **Tâches roadmap** : M16
- **Remplace** : ADR-030 (chargement du bois à la main)
- **Complète** : ADR-070, ADR-107, ADR-108

## Contexte
Test du 16/12 : aucun bouton n'agissait sur le générateur. La touche E envoie le message `DisplayWidget` (interface `BPI_BaseFactoryWidget`, ADR-070) ; le générateur ne l'implémentait pas, et son chargement passait par `Interact`, un chemin à part que seul le clic du bâton atteignait. Le développeur demande une vraie interface de dépôt, sans système parallèle propre à cette machine.

## Décision
- Le générateur a un `InventoryComponent` `Inventory` d'**un emplacement**. Il implémente `BPI_BaseFactoryWidget` : E ouvre `WBP_StorageWidget`, la même interface que le coffre (emplacement en haut, inventaire du joueur en bas, glisser-déposer, Maj pour diviser).
- Le générateur brûle le bois de cet emplacement. `FuelWood` n'est plus qu'une copie de lecture.
- Seul le bois est utile : un autre item déposé est renvoyé dans l'inventaire du joueur (le dernier à avoir ouvert l'interface) ; si ce dernier est plein, l'item reste dans l'emplacement et ne brûle pas.
- Le chargement à la main (`LoadWoodFrom`, `AddFuel`, événement `Interact`) est supprimé.
- La capacité est celle de la pile (100), et non plus `MaxFuelWood` (10, variable devenue inutilisée).

## Réalisation
- `BP_FortuneGenerator` :
  - composant `Inventory` (`slotNbr` = 1) ; `BeginPlay` appelle `Inventory.Init` avant `FindTargetMachine` ;
  - événement `DisplayWidget(Player ref)` → `LastUser` = joueur → `Create Widget(WBP_StorageWidget)` → `OpenStorage(Inventory, Player ref)` (même chaîne que `BP_BasicStorage`) ;
  - fonction `SyncFuel`, appelée au début de chaque Tick : lit l'emplacement 0 (`GetItemAt`), met `FuelWood` au nombre de bois, ou à 0 ; si l'item n'est pas du bois, `TransferSlot` vers l'inventaire de `LastUser` ;
  - consommation : après `Set FuelWood (FuelWood - 1)`, un `RemoveItemAt(0, 1)` retire la bûche de l'emplacement ;
  - texte d'état (ADR-107) : « Bois : n » (le « / max » est retiré).
- Aucun autre asset modifié, aucun C++.

## Limites
- Le titre de l'interface reste « Coffre ».
- Le contenu de l'emplacement n'est pas sauvegardé : `ApplySaveData` du générateur ne lit que `FuelWood` et `BurnTimeLeft`, et `SyncFuel` remet `FuelWood` à la valeur de l'emplacement. Un générateur chargé repart donc sans bois (à traiter avec la sauvegarde, M25).
- L'emplacement accepte n'importe quel item le temps d'un Tick, il n'y a pas de filtre dans `InventoryComponent`.
- `SyncFuel` lit `GetItemAt(0)` : si l'inventaire n'est pas initialisé, l'appel échoue et `FuelWood` passe à 0.

## Reste à faire
- Test : E sur le générateur (interface), glisser du bois (le stock du joueur baisse de la quantité déposée, le texte indique le bois, le générateur démarre), déposer un autre item (renvoyé), fermer avec E/Échap/I.
- Sauvegarde du contenu, titre de l'interface, éventuel filtre « bois seulement » dans `InventoryComponent`.
