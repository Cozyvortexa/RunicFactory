# ADR-055 — Ordre de remplissage de l'inventaire

- **Statut** : écrit, à compiler (Live Coding suffit : seul le .cpp change)
- **Date** : 2026-12-10
- **Fonctionnalité** : inventaire (`ADR/inventaire/`)
- **Tâches roadmap** : M06

## Contexte

En jeu, les items ajoutés à l'inventaire (touche I) apparaissent en bas à droite et remplissent la grille de droite à gauche, de bas en haut, au lieu de gauche à droite, de haut en bas.

## Cause

`UInventoryComponent` garde les slots vides dans `EmptySlots`, un `TSet<int32>`. `RebuildIndex` les ajoute à l'envers (du dernier index au premier), avec un commentaire qui suppose un `Pop()` de tableau. Or `SearchEmptySlot` prend le premier élément de l'itérateur du `TSet`, c'est-à-dire en pratique le premier inséré : le plus grand index. Un `TSet` ne garantit aucun ordre.

Par ailleurs, `UInventoryComponent::BeginPlay` n'appelait pas `Super::BeginPlay()`.

## Décision

- `SearchEmptySlot` renvoie le plus petit index libre : parcours de `EmptySlots` (27 éléments au plus pour le joueur) et `Remove` de l'index trouvé. Le coût est négligeable à cette taille.
- `BeginPlay` appelle `Super::BeginPlay()` avant `Init()`.
- Le type de `EmptySlots` ne change pas (pas de changement de header).

## Réalisation

- `Source/RunicFactory/Private/Inventory.cpp` : `SearchEmptySlot` et `BeginPlay` modifiés. Encodage d'origine (Windows-1252) conservé.
- Seul le `.cpp` change : Live Coding (Ctrl+Alt+F11 dans l'éditeur) suffit, sauf si la recompilation complète demandée par l'ADR-045/046 (header du belt) n'a pas encore été faite.
- Les inventaires déjà remplis gardent leur disposition ; seuls les nouveaux ajouts suivent l'ordre.
