# ADR-178 — Livre de recettes (page « Recettes » style codex)

- **Statut** : PARTIEL. Implémenté et compilé (0 erreur, 0 avertissement sur chacun des 3 assets) ; JAMAIS lancé ni vu en jeu (pas de PIE, aucune capture).
- **Date** : 2026-12-19
- **Fonctionnalité** : interface (`ADR/interface/`)
- **Tâches roadmap** : nouvelle « livre de recettes » ; liée à M14
- **Complète** : ADR-127, ADR-129, ADR-131 (menu de recettes), ADR-111 (menu pause)

## Contexte
Page « Recettes » façon codex : un menu déroulant liste les items craftables ; le choix affiche, pour chaque recette qui le produit, une barre calquée sur celle des machines (icônes d'entrée xN -> flèche + temps -> icône de sortie xQ) et la machine qui la fabrique. Listes construites à l'ouverture depuis les DataTables.

## Décision
- **[Remplacé, voir Révision 19/12] Point d'entrée : bouton « Recettes » dans `WBP_PauseMenu`.** La pause gère déjà jeu en pause, curseur, mode d'entrée et fermeture (ADR-111) ; aucune nouvelle touche (P reste réservée V12). ADR-134/138 (Carnet, touche J) n'ont pas été relus : l'option (a) n'a pas été comparée sur pièces.
- Le livre s'ouvre PAR-DESSUS la pause (`CreateWidget` + `AddToViewport`, ZOrder 50), comme `WBP_Options`. « Retour » = `RemoveFromParent` ; la pause reste dessous et garde le contrôle. Aucun mode d'entrée modifié.
- **Variante, pas réutilisation** : `WBP_RecipeRow` dépend d'une instance de `BP_IO_Factory` (variables `Factory`, `RowName`) ; il n'est pas réutilisé et n'est pas modifié. `WBP_RecipeBookRow` en reproduit la disposition SANS machine : événement `Setup` qui reçoit les données.
- Données lues : `DT_Basic_Recipe` (IngredientName, ResultName, TimeToMake, InputNeed, OutputProduce), `DT_Recipes_Multi` (Ingredients[], IngredientAmounts[], ResultName, OutputProduce, TimeToMake), `DT_Items` (Icone = Texture2D `T_Icon_*`).

## Réalisation
- `/Game/Widgets/Recipes/WBP_RecipeBookRow` (nouveau) : `MachineText` (violet #8B62F5), 3 emplacements d'ingrédients (icône + « xN », repliés si l'ingrédient vaut None), flèche « -> » avec le temps dessous, icône de sortie + « xQ ». `Setup(I0,N0,I1,N1,I2,N2,Res,Prod,TimeS,Mach)` cherche chaque icône dans `DT_Items` et renseigne les textes.
- `/Game/Widgets/Recipes/WBP_RecipeBook` (nouveau) : titre, `ItemCombo`, `ListScroll` (ScrollBox), bouton Retour.
  - `Construct` : remplit le menu déroulant en parcourant les deux DataTables (`GetDataTableRowNames`), sorties distinctes, libellé français via `ItemLabels`.
  - `OnSelectionChanged` : `ClearChildren`, puis pour chaque recette (basic puis multi) dont le libellé de sortie = item choisi : `CreateWidget` de la ligne, `Setup`, `AddChild`. Les recettes multi remplissent jusqu'à 3 ingrédients (Get 0, 1, 2).
- `WBP_PauseMenu` (modifié) : `Button_Recipes` + `Text_Recipes` ; `OnClicked` ouvre le livre. Classe du `CreateWidget` relue : `WBP_RecipeBook_C`.

### Tables locales (documentées, donc codées dans le widget)
- `ItemLabels` (Map nom -> libellé) : copie des libellés de `WBP_IO_Factory.ItemLabels` (non réutilisée car variable d'un autre widget). Un nouvel item sans entrée aurait un libellé vide : à compléter à la main.
- `MachineOf` (Map nom de recette -> machine) : SmeltIron, SmeltCopper = Fonderie ; CutStone = Forge ; MakePlank = Scierie ; WashStone = Laveuse ; IronPlate, CopperCoil, Gear = Assembleur. Lu sur les défauts : `BP_Furnace.Recipes` = SmeltIron, SmeltCopper ; `BP_Forge` = CutStone ; `BP_Sawmill` = MakePlank ; `BP_Washer` = WashStone ; `BP_MultiAssembler.MultiRecipes` = IronPlate, CopperCoil, Gear ; `BP_MultiEngraver.MultiRecipes` vide. `BP_Assembler` et `BP_Engraver` (classes distinctes de `BP_MultiAssembler/MultiEngraver`) et `MachineNames` n'ont PAS été lus : le nom de machine ne vient pas de leurs propriétés.

| Élément | Fait | Vérifié |
|---|---|---|
| `WBP_RecipeBookRow` compilé/sauvegardé | oui | oui : 0 erreur / 0 avertissement (retour outil) |
| `WBP_RecipeBook` compilé/sauvegardé | oui | oui : 0 / 0 |
| `WBP_PauseMenu` compilé/sauvegardé | oui | oui : 0 / 0 |
| Valeurs par défaut des deux Maps | oui | oui (relues) |
| Classes des `CreateWidget` (livre, ligne) | oui | oui (pin `Class` relu) |
| ComboBox rempli depuis les 2 DataTables, libellés FR | oui (graphe) | NON (jamais exécuté) |
| Lignes à icônes pour DT_Basic_Recipe | oui (graphe) | NON |
| Lignes pour DT_Recipes_Multi, tous ingrédients (3 max) | oui (graphe) | NON |
| Nom de machine au-dessus de la barre | oui (table locale) | NON |
| Rendu identique à `WBP_RecipeRow` | NON : disposition approchée, sans capture | NON |
| Infobulle du nom (ADR-130) | NON | NON |
| Test en jeu (F1 -> Recettes -> choix -> Retour), souris, Échap | NON | NON |

## Limites (honnêtes)
- Rien n'a été exécuté ni vu : fonctionnement réel, tailles, couleurs, icônes affichées, ordre des lignes : INCONNUS.
- La flèche est le texte « -> », pas l'icône de flèche de `WBP_RecipeRow` ; pas de chevron, pas de survol, pas d'infobulle.
- [Corrigé le 19/12, voir Révision] Les recettes multi lisaient `Ingredients[1]` et `[2]` sans garde de longueur (erreurs « index hors tableau » dans le journal).
- Un item qui est ingrédient mais jamais sortie n'est pas listé (pas de recette à montrer) : voulu.
- Variable morte `Acc` laissée dans `WBP_RecipeBook`. Le texte d'invite « Choisis un item… » (`ResultText`, sans accents) est un reste, effacé au premier choix.
- Le bouton est ajouté en fin de colonne, style par défaut, non aligné sur les autres boutons de la pause ; couleurs violet/gris d'ADR-154 non appliquées au bouton.
- Les tables `ItemLabels` et `MachineOf` sont locales : une nouvelle recette apparaît seule dans le ComboBox, mais il faut l'ajouter à `MachineOf` (sinon machine vide) et à `ItemLabels` (sinon libellé vide, donc option vide).
- Aucun asset du « pas touche » modifié (BP_IO_Factory, BP_Assembler, BP_Engraver, WBP_IO_Factory, DT_*). Pas de save-all, pas de PIE, pas de C++.

## Reste à faire
1. Test en jeu : F1 -> Recettes -> choisir Engrenage, Planche, Lingot de fer ; Retour.
2. Garde de longueur sur les tableaux multi ; repli du libellé sur l'id si absent de `ItemLabels`.
3. Lire `BP_Assembler`/`BP_Engraver` et `MachineNames` pour remplacer la table `MachineOf`.
4. Infobulle (ADR-130), vraie flèche, couleurs/placement du bouton de pause.

## Révision 19/12 : corrections et retrait du bouton pause

Contexte : après un PIE de l'utilisateur, le journal contenait « Attempted to access index 1 / 2 from array Ingredients_4_… / IngredientAmounts_6_… of length 1 » (WBP_RecipeBook, EventGraph, nœud Setup). Corrections faites dans l'éditeur, sans PIE ni test en jeu. « Vérifié » = relu dans le graphe et compilé ; aucune de ces corrections n'a été exécutée.

| Point | Fait | Vérifié |
|---|---|---|
| `WBP_RecipeBook` : fonctions pures `SafeIngredient(Arr, Idx)` et `SafeAmount(Arr, Idx)` (IsValidIndex puis Get ; sinon None / 0) ; les 6 `Get` directs (Ingredients/IngredientAmounts, indices 0, 1, 2) remplacés par ces appels, anciens `Get` supprimés | oui | compilé 0 erreur / 0 avertissement ; câblage relu (SafeAmount) ; exécution NON |
| Slot sans ingrédient : None passé à `Setup`, donc `Ing1Box` / `Ing2Box` repliés (Collapsed) par la logique existante (Not Equal None) | oui | relu dans le graphe ; rendu NON |
| `WBP_RecipeBookRow` : sorties `RowNotFound` des 4 `Get Data Table Row DT_Items` (3 ingrédients + sortie) étaient débranchées, ce qui stoppait la chaîne ; maintenant : ingrédient introuvable = slot replié et on continue ; sortie introuvable = texte « xQ » posé sans icône | oui | compilé 0 / 0 ; exécution NON |
| `WBP_RecipeBook` : `RowNotFound` des 4 `Get Data Table Row` de recettes laissés débranchés : dans un ForEach, la chaîne s'arrête et passe à la ligne suivante (la recette est ignorée). Aucun accès sur ce chemin | oui (analyse du graphe) | NON exécuté |
| « + » ou icônes vides pour une recette à ingrédient unique | aucun « + » dans l'arbre du widget (flèche « -> » seule) ; slots 1 et 2 repliés si None | arbre et graphe relus ; rendu NON (non capturé) |
| Autres accès sans garde : `Find` sur Maps `ItemLabels` / `MachineOf` (valeur par défaut = chaîne vide, pas d'erreur) | relu | pas d'autre Get de tableau trouvé ; recherche par nœuds « Get (a ref) » uniquement, pas de test |
| `WBP_PauseMenu` : `Button_Recipes` + `Text_Recipes` supprimés, ainsi que l'événement OnClicked, le `Create Widget` (WBP_RecipeBook_C) et l'`Add to Viewport` | oui | compilé 0 / 0 ; recherche « Recipe » dans le graphe : seuls ces 3 nœuds existaient |
| `WBP_PauseMenu` : `HowRow15` (copie de `HowRow14`, enfants `HowKeyBox15`, `HowKey15` = « P », `HowAct15` = « Livre de recettes ») | oui | compilé 0 / 0 ; rendu NON (la colonne a maintenant 16 lignes : débordement possible, non vu) |
| Bouton « Retour » du livre : `RemoveFromParent` direct, aucune référence à `WBP_PauseMenu` ni à un mode d'entrée dans le graphe | oui | relu |
| Fonction publique `CloseBook` ajoutée à `WBP_RecipeBook` (`RemoveFromParent`), à appeler par le personnage sur P | oui | compilé 0 / 0 ; non appelée |
| Compilations finales : WBP_RecipeBook, WBP_RecipeBookRow, WBP_PauseMenu | oui | 0 erreur / 0 avertissement chacun, sauvegardés un à un |

Limites : aucun test en jeu (pas de PIE). L'ouverture sur P (action d'entrée, IMC, `BP_FirstPersonCharacter`, curseur, mode d'entrée, pause du jeu) est faite par un autre agent et n'est PAS vérifiée ici ; le livre n'est actuellement plus ouvert par rien dans ces 3 assets. Le personnage devra gérer la souris et le focus, et peut fermer le livre par `CloseBook` ou le bouton Retour. Chemin des recettes basiques : aucun `Get` de tableau ; `Setup` reçoit I1/I2 = None et N1/N2 = 0 (valeurs par défaut des pins, relues). Les anciens points « Reste à faire » 1 et 4 (bouton de pause) sont caducs.
