# ADR-004 — Le belt est un objet de build comme les autres

- **Statut** : Accepté (implémenté)
- **Date** : 2026-12-08

## Contexte

Les bâtiments suivent tous le même flux :

1. un objet `DT_Items` de type `Building`, avec un `BuildingActorClass` ;
2. on le sélectionne dans la hotbar (`SwitchFocusItem` du personnage) ;
3. le personnage appelle `GridPlacer.StartPlacement(BuildingActorClass)` ;
4. clic gauche → `ConfirmPlacement`, clic droit → `CancelPlacement`. Le personnage choisit selon `bIsPlacing`.

La pose de belt en deux clics (ADR-003) ne doit pas créer un deuxième circuit d'entrées dans le personnage.

## Décision

On aiguille le belt **à l'intérieur de `BPC_GridPlacer`**. Le personnage ne change pas.

| Fonction | Aiguillage ajouté en tête |
|---|---|
| `StartPlacement(ActorClass)` | si `ClassIsChildOf(ActorClass, BP_Belt)` → `StartBeltPlacement`, sinon flux machine |
| `ConfirmPlacement` | si `bBeltMode` → `BeltClick`, retour `bSuccess = false` (rien n'est posé tant que l'étape 3 n'existe pas) |
| `CancelPlacement` | si `bBeltMode` → `CancelBeltPlacement`, sinon flux machine |
| Tick | si `bBeltMode` → pas d'`UpdateGhost` |

`StartBeltPlacement` met `bIsPlacing` à vrai : le personnage envoie donc déjà les clics vers `ConfirmPlacement` et `CancelPlacement`. Changer d'objet dans la hotbar appelle `CancelPlacement`, ce qui quitte aussi le mode belt.

L'objet `Belt` existait déjà dans `DT_Items` (`Building`, `BuildingActorClass = BP_Belt`, pile de 100). **Pour les tests**, le personnage reçoit 20 Belts dans la hotbar au démarrage, juste après le Storage.

## Conséquences

- Tout nouveau type de convoyeur qui hérite de `BP_Belt` passera automatiquement par le mode belt.
- `BP_Belt` n'implémente pas `BPI_GridPlaceable` et n'en a pas besoin : il n'utilise jamais le flux « fantôme 1 machine ».
- La consommation de l'objet (1 Belt par case) n'est pas gérée pour l'instant. Elle viendra quand le belt sera vraiment construit.
- L'ancienne liaison au clic droit sur les ports (raycast → `CreateBelt`) existe toujours hors du mode de pose. Elle sera retirée quand le nouveau flux sera complet.
- `RotatePlacement` n'est pas protégé en mode belt. Il n'a de toute façon aucun fantôme à tourner.
