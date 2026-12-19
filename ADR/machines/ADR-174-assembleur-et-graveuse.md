# ADR-174 — Assembleur et graveuse (machines de tier 1) : coquilles sans recette

- **Statut** : PARTIEL. Assets créés et compilés ; aucune recette branchée (blocage multi-ingrédients) ; rien testé en jeu.
- **Date** : 2026-12-19
- **Fonctionnalité** : machines de tier 1 (`ADR/machines/`)
- **Tâches roadmap** : V03
- **Complète** : ADR-016, ADR-021, ADR-025, ADR-033, ADR-127, ADR-128, ADR-172

## Contexte

Le GDD place l'assembleur (« combine plusieurs pièces en composants avancés », 0,5 / 1 / 2 objets par seconde, 20 / 40 / 80 mana par seconde, valeurs « proposition ») et la graveuse de runes (2 s par rune au tier 1, mêmes débits) au tier 1. Il ne donne AUCUN coût de construction. `BP_IO_Factory` ne lit que `Struct_Basic_Recipe` (un seul ingrédient) ; ADR-025 a créé `DT_Recipes_Multi` sans machine pour la consommer, et ADR-128 note que ces deux machines demanderont une autre classe.

## Décision

- `BP_Assembler` et `BP_Engraver` : copies de `BP_Washer` (enfant de `BP_IO_Factory`), sans logique ajoutée. `Recipes` vidé sur les deux : la copie portait `WashStone`, ce qui aurait fait laver de la pierre.
- Coûts **provisoires** (absents du GDD), ressources existantes : Assembleur = IronIngot x5 + Plank x5 ; Graveuse = IronIngot x5 + CutStone x5. Catégorie Production.
- Libellés « Assembleur » / « Graveuse » dans `MachineNames` (BP_FortuneGenerator).

## Réalisation

| Élément | Résultat | Vérifié |
|---|---|---|
| `/Game/Blueprint/Factory/BP_Assembler` | créé, `Recipes` = [] | compilé 0 erreur / 0 avertissement, sauvegardé |
| `/Game/Blueprint/Factory/BP_Engraver` | créé, `Recipes` = [] | compilé 0 erreur / 0 avertissement, sauvegardé |
| `DT_Items` | lignes `Assembler`, `Engraver` (Building, pile 1) ajoutées | `imported` 2, 0 invalide ; relecture complète des 27 lignes existantes non refaite après coup |
| `DT_BuildCosts` | lignes `Assembler`, `Engraver` ajoutées | `imported` 2 ; idem |
| `MachineNames` | `BP_Assembler_C`, `BP_Engraver_C` ajoutés, 7 entrées existantes réécrites à l'identique | recompilé (voir réponse) |
| `ItemLabels` (WBP_IO_Factory) | NON modifié | volontaire : widget voisin des runes, risque d'écrasement concurrent |
| Recette assembleur / graveuse | NON | blocage ci-dessous |
| Jeu (pose, menu B, mana) | NON | aucun test en jeu |

## Limites honnêtes

- Les deux machines ne fabriquent rien : une machine sans recette ne fait rien. Placer les items dans le menu de construction n'a pas été essayé.
- `import_rows` remplace par ligne : seules des lignes nouvelles ont été passées ; colonnes `Icone`/`mesh` des deux nouvelles lignes à `None`.
- Mesh cube hérité, pas de rune consommée, `ManaDemandPerSecond` hérité (non réglé sur 20/40/80).
- Coûts de construction inventés (provisoires).

## Blocage : ce qui exige une autre classe que BP_IO_Factory

- **Assembleur** : recettes `IronPlate`, `CopperCoil`, `Gear` (2 ingrédients pour `Gear`). `BP_IO_Factory` ne gère qu'un ingrédient ; il faut lire `DT_Recipes_Multi`, vérifier plusieurs stocks d'entrée et consommer plusieurs items. Je n'ai pas trouvé de support Blueprint existant et n'ai pas inventé de C++ (compilation impossible ici).
- **Graveuse** : doit consommer des matériaux et produire une rune (`RuneName`) ; les runes/données de runes appartiennent à un autre chantier. Recette non créée.
- Option légère pour l'assembleur seul : `IronPlate` et `CopperCoil` sont à un seul ingrédient (2 lingots) ; `InputNeed` de `Struct_Basic_Recipe` pourrait les porter dans `DT_Basic_Recipe`, mais cela ajoute des lignes et n'a pas été décidé.

## Reste à faire

1. Classe/composant multi-ingrédients (`BP_MultiIO_Factory`) lisant `DT_Recipes_Multi`, puis réparenter `BP_Assembler`.
2. Recette(s) de graveuse, après décision sur les runes.
3. Libellés `ItemLabels` (« Assembleur », « Graveuse »), icônes et meshes.
4. Valider les coûts ; essai en jeu ; V05 non abordée.
