# ADR-053 — Création du widget des machines IO au BeginPlay (FactoryWidget jamais assigné)

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : machines (`ADR/machines-forge-scierie/`)
- **Tâches roadmap** : M13, M09
- **Corrige** : ADR-033, ADR-050

## Contexte
En jeu, appuyer sur E devant une fonderie (`BP_Furnace`, enfant de `BP_IO_Factory`, ADR-033) produit
« Accessed None trying to read (real) property FactoryWidget in BP_IO_Factory_C » sur les nœuds
`SetWidget`, `SetFactoryRef`, `Display InternalSlot` et `DisplayWidget` de l'Event `DisplayWidget`
(interface `BPI_BaseFactoryWidget`) de `BP_IO_Factory`. Le développeur avait déjà rencontré ce bug :
le widget doit être défini au BeginPlay, avec un repli sur le widget de base.

## Cause
- `FactoryWidget` est une variable de **`BP_IO_Factory`** (type `WBP_IO_Factory_C`, défaut `None`) ;
  elle n'existe pas dans `BP_BaseFactory`.
- Une recherche dans tout le projet ne trouve **aucun nœud `Set FactoryWidget`** : la variable n'est
  que lue (`Get FactoryWidget`) dans l'Event `DisplayWidget`. Aucun `Create Widget` n'alimente donc
  la variable, ni dans le BeginPlay, ni ailleurs. Une redirection résiduelle
  `/Game/FactoryHUD/WBP_IO_Factory` montre que le widget a été déplacé vers
  `/Game/Widgets/Factory/` ; la création a vraisemblablement été perdue lors d'un remaniement.
- Ce n'est **pas** un problème d'appel au parent : `BP_IO_Factory`, `BP_Furnace`, `BP_Forge`,
  `BP_Sawmill` et `BP_Extractor` appellent tous `Parent: BeginPlay`. `BP_BaseFactory` n'a pas de
  BeginPlay ; sa fonction `DisplayWidget` crée `WBP_BaseFactoryWidget` à chaque appel (pas de
  variable stockée), elle n'est donc pas concernée.
- Il n'existe pas de variable « classe de widget » configurable : la classe est figée par le type
  de `FactoryWidget` (`WBP_IO_Factory_C`), donc les enfants ne peuvent pas l'écraser avec None.

## Décision
- Ajouter dans `BP_IO_Factory` une fonction **`InitFactoryWidget`** :
  `IsValid(FactoryWidget)` → sinon `Create Widget (WBP_IO_Factory)` → `Set FactoryWidget`.
- L'appeler **au BeginPlay** de `BP_IO_Factory`, juste après `Parent: BeginPlay` (donc pour tous les
  enfants qui appellent le parent : fonderie, forge, scierie, extracteur).
- L'appeler aussi **en tête de l'Event `DisplayWidget`** (garde : si le widget est encore None,
  il est créé à ce moment au lieu de planter).
- Repli « widget de base » : non implémenté sous forme de variable de classe, car `FactoryWidget`
  est typé `WBP_IO_Factory_C` (un `WBP_BaseFactoryWidget` ne peut pas y être stocké). Le repli de
  base existe déjà de fait : `BP_BaseFactory.DisplayWidget` crée `WBP_BaseFactoryWidget` pour toute
  machine qui ne surcharge pas DisplayWidget.

## Réalisation
- `BP_IO_Factory` (compilé, sauvegardé) :
  - nouvelle fonction `InitFactoryWidget` (Branch sur `Is Valid`, branche False → `Create Widget`
    classe `/Game/Widgets/Factory/WBP_IO_Factory.WBP_IO_Factory_C` → `Set FactoryWidget`) ;
  - EventGraph : `Event BeginPlay → Parent: BeginPlay → InitFactoryWidget → Set Timer by Event…` ;
  - EventGraph : `Event DisplayWidget → InitFactoryWidget → SetWidget → SetFactoryRef →
    Display InternalSlot → DisplayWidget` (la création d'ActionsPanel d'ADR-050 dans
    `WBP_IO_Factory` reste inchangée).
- `BP_Furnace`, `BP_Forge`, `BP_Sawmill`, `BP_Extractor` recompilés et sauvegardés sans erreur ni
  avertissement.
- `BP_Extractor` : son Event `DisplayWidget` surchargé (ADR-050) crée `WBP_Extractor` sans appeler
  le parent ; il n'est pas affecté. Effet secondaire mineur : via `Parent: BeginPlay`, il crée aussi
  un `WBP_IO_Factory` jamais affiché (coût négligeable).
- `BP_BaseFactory`, `WBP_IO_Factory`, `WBP_IOFactoryActions` non modifiés.
- Points à vérifier en jeu : le widget est désormais **réutilisé** entre deux ouvertures (au lieu
  d'être neuf) ; vérifier que `SetWidget` (AddToViewport) / la fermeture ne posent pas de problème
  de double ajout ou d'état résiduel (ActionsPanel recréé à chaque `DisplayWidget`).
