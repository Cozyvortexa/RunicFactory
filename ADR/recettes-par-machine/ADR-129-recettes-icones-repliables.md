# ADR-129 — Choix de recette repliable, en icônes, avec quantité produite

- **Statut** : implémenté, vérifié en Play (fonderie et scierie, clics déclenchés par script ; à confirmer à la souris)
- **Date** : 2026-12-16
- **Fonctionnalité** : recettes par machine (`ADR/recettes-par-machine/`)
- **Tâches roadmap** : M14
- **Complète** : ADR-127, ADR-115, ADR-116

## Contexte

Le panneau « Recette » d'ADR-127 était toujours ouvert et en texte. Demande : le replier, montrer les icônes entrée → sortie, le temps de fabrication, et préparer les recettes qui produisent plusieurs unités.

État constaté avant modification :

- `Struct_Basic_Recipe` avait **déjà** un champ `OutputProduce` (entier). Il était déjà transmis à `CreateItem` et déjà ajouté au contenu de la sortie dans le test de place de `TryStartCraft`. Aucune modification du struct ni des DataTables.
- `CreateItem` ne fait rien si la quantité vaut 0 ou moins : une ligne à 0 aurait consommé l'entrée sans rien produire.
- Le temps réellement utilisé est `BaseCraftTime / Speed`. `Speed` est propre à la machine (1 partout aujourd'hui), mais `BaseCraftTime` est **écrasé par le `TimeToMake` de la ligne de recette** dans `Set focus recipe`. Le temps est donc aujourd'hui défini par recette (fonderie 1 s, scierie 2 s, forge 2 s, laveuse 1 s), puis divisé par la vitesse de la machine.

## Décision

- Un bouton d'en-tête « Recette + / - » plie et déplie la liste ; la liste est repliée à chaque `BuildRecipeList`, donc à chaque ouverture.
- Une ligne de recette est un second bouton (icônes) dans `WBP_RecipeRow`. « Automatique » garde le bouton texte d'origine.
- Le temps affiché est `TimeToMake / Speed`, la même formule que le minuteur.
- Pas de nouveau champ : `OutputProduce` est réutilisé, borné à 1..100 aux deux endroits où la machine le lit (test de place, production) et dans l'affichage. Le reste de la machine à états n'est pas modifié.

## Réalisation

- `WBP_BaseFactoryWidget` : `RecipeHeaderBtn` + `RecipeHeaderText` au-dessus de `RecipeList`, ancien titre masqué, `OnClicked` qui bascule la liste.
- `WBP_IO_Factory` : `BuildRecipeList` replie la liste et remet « Recette + » avant de construire les lignes.
- `WBP_RecipeRow` : `IconButton` (icône d'entrée, flèche, temps, icône de sortie, « ×N » si N > 1). Icônes lues dans `DT_Items` ; sans icône, le nom est affiché (moitié correspondante du libellé d'ADR-127). La recette choisie porte un chevron orange « < » à droite ; « Automatique » choisie reste en texte orange.
- `BP_IO_Factory` : un `Clamp(OutputProduce, 1, 100)` dans `TryStartCraft` (test de place) et un dans l'`EventGraph` (`StartCraft` → `CreateItem`). `BP_Washer` en hérite.
- Copies d'avant modification : `Saved/Temp/ADR129_backup/` (supprimables).

### Où régler la quantité produite

`Content/Structure/DT_Basic_Recipe` → ouvrir la ligne de la recette (ex. `MakePlank`) → champ **`OutputProduce`** → mettre 4 → sauvegarder la table. 0 se comporte comme 1.

### Vérifié

En Play, machines temporaires, sans mana pour la scierie, autosave arrêtée :

| Essai | Résultat |
|---|---|
| Scierie, `MakePlank` à 4 (en mémoire seulement), 3 bois, sortie à 94 planches | 1 fabrication : sortie 98, puis « Bloqué : sortie pleine », 2 bois conservés |
| Même ligne, affichage | icône bois → icône planche, « 2 s », « ×4 » (capture) |
| Recette à `OutputProduce` = 0 (tableau de l'instance modifié en Play), 2 bois, sortie à 10 | sortie 12, entrée vide : 0 traité comme 1 |
| Ouverture de la fenêtre | liste repliée, « Recette + » (capture) |
| Clic sur l'en-tête (délégué déclenché) | dépliée, puis repliée au clic suivant |
| Réaffichage de la fenêtre | liste repliée |
| Icône de `Plank` retirée en mémoire | le nom s'affiche à la place de l'icône |
| Fonderie, clic sur la ligne cuivre (délégué déclenché) | `SelectedRecipe` = `SmeltCopper`, chevron orange sur cette ligne, « 1 s » (capture) |
| `DT_Basic_Recipe` rechargée depuis le disque après les essais | 5 lignes identiques à l'état initial, toutes à `OutputProduce` = 1 ; aucun paquet modifié non sauvegardé |

`Autosave_0.sav` (6086 octets) et `Manuel.sav` (3253 octets) : même taille et même mtime avant et après. Aucun acteur de test ni changement de niveau sauvegardé.

## Limites

- Aucun clic réel à la souris. Les essais de fabrication ont posé les cases par script et appelé `TryStartCraft` : pas de tapis, pas de mana réelle, pas de build empaqueté, pas de sauvegarde/rechargement.
- Forge et laveuse non ouvertes (même code et même widget, non testées individuellement).
- Le fond coloré prévu derrière la ligne choisie (`SelBorder`) reçoit bien sa couleur mais ne s'affiche pas (même symptôme que les fonds de bouton d'ADR-127, cause non trouvée). La sélection est portée par le chevron orange.
- Vérifié à une seule taille de fenêtre, petite : les icônes y sont petites. Le correctif de marge du nom de repli face au « ×N » n'a pas été revu en capture.
- Une valeur au-dessus de 100 est ramenée à 100. Le test de place sur une sortie vide suppose une pile maximale d'au moins N (vrai pour les ressources actuelles, pile de 100).
- Le point préexistant d'ADR-127 (autre minerai arrivé pendant une fabrication en Automatique) n'est pas traité.

## Reste à faire

- Essai à la souris sur les quatre machines, avec tapis.
- Décider si le temps doit vraiment devenir un réglage de machine : aujourd'hui il vient de `TimeToMake` dans la recette.
- Ajuster taille des icônes et style de sélection selon le goût.
