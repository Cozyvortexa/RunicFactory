# ADR-041 — Garde IsValid(Belt) dans les ports quand le belt branché est détruit

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : belt (`ADR/Belt/`)
- **Tâches roadmap** : M08, M11

## Contexte

Après la démolition d'un belt branché à une machine, le log se remplit en boucle (~toutes les 0,2 s) de :

- `Attempted to access BP_Belt_C_0 via property Belt, but BP_Belt_C_0 is not valid (pending kill or garbage)` (TryPullItem / BP_InputPort, TryPushItem / BP_OutputPort) ;
- puis `Accessed None trying to read (real) property Belt in BP_BasePort_C`.

État constaté dans les Blueprints :

- `BP_BasePort` déclare `Belt` (BP_Belt_C), `Position` et le booléen d'état « connecté » `LinkIsValid`.
- La connexion passe par l'interface `BPI_Port` : `OnPortLinked(Rail)` fait `Set Belt = Rail` → `Set LinkIsValid = true` → `Set Position`. `OnPortUnLinked` ne fait que `Set LinkIsValid = false` (Belt n'est pas remis à None).
- `TryPullItem` (BP_InputPort) et `TryPushItem` (BP_OutputPort) testaient seulement `LinkIsValid` puis appelaient l'interface sur `Belt`. Quand le belt est détruit sans que `OnPortUnLinked` soit appelé, `LinkIsValid` reste vrai alors que `Belt` est en attente de destruction puis None : d'où les erreurs, répétées par le polling des machines.
- `RemoveLastItem` (BP_InputPort, appelé périodiquement par `BP_BaseFactory` « Get Item from port » et par `BP_BasicStorage`) appelait `RemoveLastItemFromBelt` sur `Belt` sans aucune garde.

## Décision

Ajouter au début de chaque fonction de port qui lit `Belt` une garde `IsValid(Belt)` :

- **faux** → `Set Belt` (sans valeur, donc None), `Set LinkIsValid = false`, puis `Return` avec la valeur par défaut (`Succes = false`, `Item` par défaut) ;
- **vrai** → chemin existant inchangé (Branch `LinkIsValid` puis appel au belt).

Seule la liaison entrée de fonction → premier nœud est remplacée ; aucun nœud existant n'est supprimé ou modifié.

Le port s'auto-répare donc : il repasse à l'état « non connecté » dès le premier appel après la destruction du belt, sans dépendre de `OnPortUnLinked`.

## Conséquences

- Plus d'erreurs « pending kill » / « Accessed None » sur `Belt` dans les ports ; la machine voit simplement un échec (`Succes = false`) comme pour un port non connecté.
- Reconnexion : `OnPortLinked` écrit `Belt` et `LinkIsValid = true` sans condition, donc un nouveau belt posé sur le même port se rebranche normalement après la remise à None. Aucun changement nécessaire (vérifié par inspection, pas en jeu).
- Coût : un `IsValid` + Branch par appel, négligeable.
- `OnPortUnLinked` ne remet toujours pas `Belt` à None ; c'est sans effet grâce à la garde, mais pourrait être complété plus tard par cohérence.
- Le chemin de démolition (BPC_GridPlacer / BP_Belt) n'est pas modifié : il n'appelle apparemment pas `OnPortUnLinked` sur les ports aux extrémités ; à vérifier hors de ce périmètre.

## Réalisation

Modifié (compilé et sauvegardé, 0 erreur / 0 warning) :

- `/Game/Blueprint/Port/BP_InputPort` — fonctions `TryPullItem` et `RemoveLastItem` : Get Belt → IsValid → Branch ; else → Set Belt (None) → Set LinkIsValid(false) → Return (Succes=false) ; then → ancien premier nœud (Branch LinkIsValid / RemoveLastItemFromBelt).
- `/Game/Blueprint/Port/BP_OutputPort` — fonction `TryPushItem` : même garde ; then → ancien Branch LinkIsValid.

Non modifié :

- `BP_BasePort` : aucune lecture de `Belt` hors `OnPortLinked` (écriture) ; `RemoveLastItem` de base ne lit pas `Belt`. Event graphs des trois ports sans lecture de `Belt`.
- BPC_GridPlacer, IMC_Default (hors périmètre, modifiés par un autre agent).

Vérification : recompilation sans sauvegarde de `/Game/Blueprint/Factory` (7 Blueprints, dont BP_IO_Factory, BP_BaseFactory et les machines : 0 échec, 0 signalé), `BP_BasicStorage` et `BP_BasePort` : 0 erreur. Éditeur hors Play In Editor au moment des modifications.

Reste : test en jeu (poser belt → démolir → vérifier log propre → reposer un belt sur le même port → vérifier le transfert d'items).
