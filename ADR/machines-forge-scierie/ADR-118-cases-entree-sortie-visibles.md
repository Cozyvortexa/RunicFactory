# ADR-118 — Cases « Entrée » et « Sortie » visibles dans l'interface des machines

- Statut : Acceptée (à confirmer en jeu à la souris)
- Date : 2026-12-16
- Fonctionnalité : interface des machines de transformation (fonderie, forge, scierie)
- Tâches roadmap : M13
- Complète : ADR-053, ADR-069

## Contexte
Dans l'interface ouverte avec E (`WBP_IO_Factory`), les cases d'entrée et de sortie sont des instances de `WBP_InventorySlot`. Vide, une case n'a pas d'icône (`imageSlot` rendu transparent) ni de repère contrasté : le joueur ne voit pas où déposer. La sortie est construite de la même façon et a le même problème.

## Décision
- Ne pas modifier `WBP_InventorySlot`, partagé avec l'inventaire joueur, le coffre et le générateur de fortune (ADR-117).
- Ajouter les repères dans `WBP_BaseFactoryWidget`, à la position des NamedSlots `Input_NamedSlot` et `Output_NamedSlot`, masqués par défaut. Seul `WBP_IO_Factory` les affiche.
- Les repères sont en `HitTestInvisible` (conteneur et enfants) pour ne pas intercepter clics ni dépôts.

## Réalisation
- `WBP_BaseFactoryWidget` : nouveau `CanvasPanel` `SlotHints` (Collapsed par défaut) contenant `InputSlotFrame` et `OutputSlotFrame` (cadres arrondis, contour clair de 2 px, fond blanc à 7 %) ainsi que `InputSlotLabel` (« Entrée ») et `OutputSlotLabel` (« Sortie ») sous les cadres.
- `WBP_IO_Factory` : `Event Construct` → `Parent: Construct` → `SlotHints.SetVisibility(HitTestInvisible)`.
- Les deux widgets sont compilés (0 erreur, 0 avertissement) et sauvegardés.

Vérifié :
- En Play, sur une fonderie temporaire (créée dans le monde PIE, disparue à l'arrêt), interface ouverte par appel de `DisplayWidget` : capture d'écran montrant les deux cadres alignés sur les cases vides, avec « Entrée » et « Sortie ».
- `SlotHints` est bien en `HIT_TEST_INVISIBLE` à l'exécution.
- Dépôt par la vraie fonction `HandleDrop` de `InputSlot` (opération `BP_InventoryDragOp` depuis l'inventaire joueur, 100 Stone) : retour `True`, `InputStorage` passe de vide à Stone x100.

## Limites
- Pas de glisser-déposer réel à la souris : `HandleDrop` a été appelé directement, ce qui ne passe pas par le hit-test de Slate. L'absence d'interception repose sur la visibilité `HitTestInvisible`.
- Le glisser hors de la case (entrée ou sortie) n'a pas été rejoué. Aucun code de ce chemin n'a été modifié.
- Testé sur la fonderie seulement. Forge et scierie utilisent le même widget via `BP_IO_Factory`, mais n'ont pas été ouvertes.
- Inventaire joueur, coffre et générateur de fortune non rouverts ; leurs assets n'ont pas été modifiés.
- Une seule taille de fenêtre vérifiée. Les repères sont en coordonnées fixes, comme les NamedSlots : si on déplace ces derniers, il faut déplacer `SlotHints`.
- L'appel de test de `DisplayWidget` sans paramètre `PlayerRef` a produit des « Accessed None » sur `PlayerRef` dans `WBP_BaseFactoryWidget`, imputés à ce mode d'appel ; l'ouverture normale avec E n'a pas été rejouée.

## Reste à faire
- Confirmer en jeu : ouvrir fonderie, forge et scierie avec E, déposer dans « Entrée » à la souris, ressortir l'objet, prendre depuis « Sortie ».
- Cocher M13 dans la roadmap après cette confirmation.
