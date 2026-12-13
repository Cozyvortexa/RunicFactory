# ADR-101 — Catégories dans le menu de construction

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-13
- **Fonctionnalité** : construction (`ADR/construction/`)
- **Tâches roadmap** : M07
- **Complète** : ADR-047, ADR-052, ADR-087 (reste à faire, point 4)

## Contexte
`WBP_BuildMenu` affichait les bâtiments en une seule liste, dans l'ordre des lignes de `DT_Items`. `DT_BuildCosts` (ADR-087) porte déjà une colonne `Category`, non utilisée par le menu.

## Décision
Des en-têtes dans la liste existante, plutôt que des onglets : aucun changement de mise en page ni de `WBP_BuildMenuEntry`.

- Ordre des groupes : Transport, Production, Stockage, Mana, Autres.
- « Autres » reçoit tout bâtiment absent de `DT_BuildCosts`, ou dont la catégorie n'est pas l'une des quatre précédentes.
- Un groupe vide n'a pas d'en-tête.
- Les coûts en ressources ne sont pas affichés (la pose ne les prélève pas encore, ADR-087).

## Réalisation
`/Game/Widgets/Build/WBP_BuildMenu` (compilé : 0 erreur, 0 avertissement ; sauvegardé) :
- nouvelle fonction `GroupEntriesByCategory`, appelée à la sortie `Completed` de la boucle de `Event Construct`. Elle mémorise les entrées, vide `EntryList`, puis les rajoute catégorie par catégorie, précédées d'un `TextBlock` « — Catégorie » créé à l'exécution ;
- `RefreshCounts` : ajout d'un Branch sur `bSuccess` du cast `WBP_BuildMenuEntry`. Sans lui, les en-têtes provoqueraient des « Accessed None » toutes les 0,5 s ;
- variables ajoutées (catégorie Grouping) : `GroupEntries`, `CurrentCategory`, `EntryCategory`, `bHeaderAdded`.

Non modifiés : `WBP_BuildMenuEntry`, `DT_Items`, `DT_BuildCosts`, `BP_FirstPersonCharacter`, `BPC_GridPlacer`. Aucun C++.

## Reste à faire
Test en jeu (PIE non lancé) :
- ouvrir le menu avec B : en-têtes présents, chaque bâtiment listé une seule fois sous la bonne catégorie ;
- cliquer une entrée de chaque groupe (la pose démarre), y compris après une réouverture du menu ;
- menu ouvert, vérifier que « × N » et le grisé se rafraîchissent sans erreur dans le log ;
- vérifier la lisibilité des en-têtes : police et couleur par défaut du `TextBlock`, à ajuster au style du menu.

Restent aussi les points 1 à 3 de l'ADR-087 (coût prélevé à la pose, affichage des coûts, remboursement).
