# ADR-033 — Fonderie, forge et scierie basées sur BP_IO_Factory

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : machines de tier 1 (`ADR/machines-forge-scierie/`)
- **Tâches roadmap** : M13, M14
- **Remplace en partie** : ADR-021 (forge et scierie dupliquées depuis `BP_Manual_Furnace`)

## Contexte

Un audit des graphes montre que `BP_Manual_Furnace`, `BP_Manual_Forge` et `BP_Manual_Sawmill` héritent de `BP_BaseFactory` mais n'ont aucune logique de craft : `TryStartCraft` et `StartCraft` ne sont réellement implémentés que dans `BP_IO_Factory` (enfant de `BP_BaseFactory`). `InternalPowerStorage` n'est lu par aucun nœud, et seul `BP_Extractor` lit `EnergyCostPerCraft`.

`BP_IO_Factory` est la vraie machine : un port d'entrée et un port de sortie (composants `BP_InputPort` et `BP_OutputPort`), `InputStorage` et `OutputStorage`, un tableau `Recipes` chargé depuis `DT_Basic_Recipe` au `BeginPlay`, un widget (`WBP_IO_Factory`) et le craft. Cette classe est conçue pour **une entrée et une sortie**. Cela convient à la fonderie, la forge et la scierie (recettes à un seul ingrédient). Cela ne conviendra pas à l'assembleur ni à la graveuse (recettes multi-ingrédients, ADR-025) : ils demanderont une classe à plusieurs entrées.

## Décision

- Les machines de tier 1 deviennent trois Blueprints enfants de `BP_IO_Factory`, créés comme vrais enfants (et non par duplication) dans `/Game/Blueprint/Factory/` : `BP_Furnace` (Recipes : Raffinage, SmeltIron, SmeltCopper), `BP_Forge` (CutStone) et `BP_Sawmill` (MakePlank).
- Les lignes `ManualFurnace`, `ManualForge` et `ManualSawmill` de `DT_Items` pointent vers ces nouvelles classes.
- Les Blueprints `BP_Manual_*` ne sont pas supprimés : ils sont laissés tels quels, inutilisés. Leur suppression sera proposée au développeur.
- Le mana des machines (`ManaStorage`, `bRequiresMana`) reste hérité de `BP_BaseFactory` : la consommation par craft reste à brancher dans `BP_IO_Factory` (hors de cet ADR).

## Conséquences

- Les trois machines gagnent d'un coup ports, stockages, craft et widget.
- Le Blueprint `BP_Manual_*` n'étant plus utilisé, `InternalPowerStorage` disparaît du jeu sans suppression de code.
- Il reste à tester en jeu la pose, la sélection de recette et le craft de chaque machine.

## Réalisation

- Une première tentative par duplication de `BP_IO_Factory` a échoué à la compilation : le widget attend une référence de type `BP_IO_Factory` (`SetFactoryRef`), qu'une copie indépendante n'est pas. La copie ratée (`BP_Furnace`, créée quelques secondes plus tôt) a été supprimée, puis les trois Blueprints ont été recréés comme enfants de `BP_IO_Factory`.
- `BP_Furnace`, `BP_Forge` et `BP_Sawmill` compilent sans erreur. Leur tableau `Recipes` est réglé par défaut (voir Décision).
- Les lignes `ManualFurnace`, `ManualForge` et `ManualSawmill` de `DT_Items` pointent vers elles (seul `BuildingActorClass` change ; les noms de lignes restent pour ne pas casser les hotbars).
- Les machines gardent le mesh cube de `BP_IO_Factory` : meshes définitifs à faire.
- Les `BP_Manual_Furnace`, `BP_Manual_Forge` et `BP_Manual_Sawmill` ne sont plus référencés par `DT_Items`. Le développeur a autorisé leur suppression : ils ont été supprimés (10 décembre 2026) et le dossier `ManualFactory` est vide. Les redirecteurs restants à la racine de `/Game/Blueprint` (`BP_BaseFactory`, `BP_Extractor`) n'ont pas été touchés.
