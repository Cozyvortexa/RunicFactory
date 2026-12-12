# ADR-080 — BP_ManaGenerator et entrées DT_Items du réseau de mana

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-11
- **Fonctionnalité** : réseau de mana (`ADR/mana-machines/`)
- **Tâches roadmap** : M17, M18
- **Complète** : ADR-078, ADR-047

## Contexte
L'ADR-078 a posé le cœur C++ du réseau (`AManaGenerator`, `AManaPylon`). Il restait à fournir un Blueprint de générateur posable avec le GridPlacer, et à rendre le pylône et le générateur disponibles dans le menu B (ADR-047).

Constats sur le projet :
- `GridPlacer` (`BPC_GridPlacer`) pose et démolit via l'interface `BPI_GridPlaceable` (`GetPlacementData`, `OnPlaced`, `OnRemoved`, `SetPreviewState`). `RemoveTargeted` teste « Does Object Implement Interface » sur `BPI_GridPlaceable`, puis appelle `RefundBuilding`, qui retrouve la ligne de `DT_Items` par `BuildingActorClass`.
- `BP_BasicStorage` et `BP_BaseFactory` implémentent cette interface (`GetPlacementData` seulement ; les trois autres fonctions restent vides). `BP_FortuneGenerator` ne l'implémente pas.
- La table est `/Game/Structure/Storage/DT_Items` (struct `ItemBase`). Colonnes : `ItemName`, `MaxStackSize`, `Icone`, `ItemType`, `mesh`, `EquipmentActorClass`, `BuildingActorClass`, `BuildingHologramMesh`. Il n'y a **aucune colonne de coût**.
- `WBP_BuildMenu` (`/Game/Widgets/Build/`) parcourt toutes les lignes de `DT_Items` (`Get Data Table Row Names`) et ne garde que celles où `Is Valid Soft Class Reference(BuildingActorClass)` est vrai. Le nom affiché est `ItemName`. Le compteur est `GetOwnedItemCount(ItemName)`, et l'entrée est grisée si le compte vaut 0.

## Décision
- `BP_ManaGenerator` est un enfant Blueprint de `AManaGenerator` qui implémente `BPI_GridPlaceable`, avec le même mécanisme que `BP_BasicStorage`.
- Deux lignes de bâtiment sont ajoutées à `DT_Items` dans le format exact des lignes existantes (`ItemType` = `Building`, icône / mesh / hologramme à `None`, comme `Storage`, `Extractor`, `ManualFurnace`).
- **Pas de coût de pose** : le format n'en prévoit pas. Comme pour les autres bâtiments (ADR-009), le coût est l'objet-bâtiment lui-même : la pose consomme un exemplaire de l'item dans l'inventaire. Rien n'est inventé.
- `ItemName` reste égal au nom de ligne (`ManaPylon`, `ManaGenerator`), comme toutes les lignes existantes, car le menu et l'inventaire utilisent `ItemName` comme clé (`GetOwnedItemCount`). Les libellés « Pylône de mana » et « Générateur de mana » ne sont donc pas dans la table.

## Réalisation
- `/Game/Blueprint/Mana/BP_ManaGenerator` (parent `/Script/RunicFactory.ManaGenerator`) :
  - composant `Body` : cube du moteur `/Engine/BasicShapes/Cube`, échelle (1.2, 1.2, 1.5), décalé de +75 en Z (base au sol), matériau existant `M_ManaPylon_Post` (violet, créé pour le pylône) ;
  - composant `NameLabel` (TextRender, « Générateur de mana », hauteur de 190, taille 22) ;
  - interface `BPI_GridPlaceable` implémentée ; `GetPlacementData` renvoie Footprint (2, 2) (cellule de 100 uu), HeightMeters 1.5, bCanRotate vrai, PivotOffset (0, 0, 0) (l'origine de l'acteur est au sol, contrairement au `0,0,50` des machines à cube centré), DisplayName « Générateur de mana » ; `OnPlaced`, `OnRemoved` et `SetPreviewState` laissés vides ;
  - valeurs par défaut héritées du C++ : `ManaPerSecond` 300 et `bActive` vrai (aucun override) ;
  - compilé sans erreur, sauvegardé.
- `/Game/Structure/Storage/DT_Items` (19 lignes avant, 21 après), ajoutées par `import_rows` sans effacer l'existant et relues :
  - `ManaPylon` : `ItemName` ManaPylon, `MaxStackSize` 10, `ItemType` Building, `BuildingActorClass` `/Game/Blueprint/Mana/BP_ManaPylon.BP_ManaPylon_C` ;
  - `ManaGenerator` : `ItemName` ManaGenerator, `MaxStackSize` 1, `ItemType` Building, `BuildingActorClass` `/Game/Blueprint/Mana/BP_ManaGenerator.BP_ManaGenerator_C`.
- `BP_ManaPylon` existait au moment de la vérification (créé par l'autre tâche), donc la ligne du pylône porte bien sa classe.
- `WBP_BuildMenu` lu sans modification : les deux lignes remplissent le critère (`BuildingActorClass` valide), elles apparaissent donc dans le menu B.

## Reste à faire
- **Donner les items au joueur pour tester** : l'entrée du menu est grisée tant que le joueur n'a pas au moins 1 `ManaPylon` / `ManaGenerator` en inventaire. Il n'existe pas de recette ni de coût en ressources ; une fabrication (établi, recette) ou un coût en lingots reste à concevoir si on veut le coût du brief (ex. 5 IronIngot, 10 IronIngot + 5 CopperIngot), ce qui demande une nouvelle colonne ou un système de recettes.
- **Libellés français** : `ItemName` sert de clé d'inventaire et de texte du menu. Les libellés « Pylône de mana » / « Générateur de mana » demandent une colonne de nom affiché (ou une table de textes) et une adaptation du menu.
- Icône (`Icone`) et mesh d'item à fournir (pas d'icône : l'image du menu est vide, comme pour `Storage`).
- À valider en jeu : empreinte 2x2 et décalage de pivot (0,0,0) sur la grille, démolition par X et remboursement, raccordement au pylône le plus proche (MachineRange 1000 uu), matériau violet provisoire (réutilise `M_ManaPylon_Post`).
- Non testé en PIE (jamais lancé).
