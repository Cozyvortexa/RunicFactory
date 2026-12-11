# ADR-043 — Items absents sur le tapis : diagnostic (pas de défaut trouvé dans les ports)

- **Statut** : diagnostic seulement, aucun correctif appliqué (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : belt (`ADR/Belt/`)
- **Tâches roadmap** : M11
- **Corrige** : aucun. ADR-041 a été vérifié et n'est pas fautif.

## Contexte
Rapport du développeur : « je ne vois plus d'item transiter sur le tapis », constaté après les changements du jour
(ADR-035, 037, 039/042 et surtout ADR-041, qui ajoute une garde `IsValid(Belt)` dans les ports).

## Cause
Je n'ai pas trouvé de cause dans le périmètre que j'avais le droit de modifier (BP_BasePort, BP_InputPort, BP_OutputPort).
Voici ce que j'ai vérifié dans l'éditeur.

- **Garde ADR-041 correcte dans les 3 fonctions.**
  - `BP_OutputPort.TryPushItem` : Entry → Branch(IsValid(self.Belt)). La branche **vrai** va au Branch(LinkIsValid), qui
    est le premier nœud de l'ancien chemin. La branche **faux** fait Set Belt=None → Set LinkIsValid=false → Return Succes=false.
  - `BP_InputPort.TryPullItem` : même structure. La branche **vrai** va au Branch(LinkIsValid), le premier nœud de l'ancien chemin.
  - `BP_InputPort.RemoveLastItem` : la branche **vrai** va à RemoveLastItemFromBelt, le premier nœud de l'ancien chemin.
    Cette fonction n'a pas de test LinkIsValid, et rien ne montre qu'elle en ait eu un avant.
  - Les pins ne sont pas inversées : ReturnValue du nœud `Is Valid` (KismetSystemLibrary) → Condition, then = valide.
  - Chaque `Get Belt` lit bien la variable `Belt` du port (self, BP_BasePort_C).
  - L'ancien test `LinkIsValid` est toujours présent dans TryPush et TryPull.
- **`BP_BasePort.OnPortLinked`** : Set Belt = Rail → Set LinkIsValid = true → Set Position → Return. C'est correct.
- **Liaison à la pose** : `BPC_GridPlacer.BuildBeltFromPath` fait SpawnActor BP_Belt, puis `CreateBeltFromPath(BeltStartPort, BeltEndPort, ...)`,
  puis RegisterCells, puis AutoLinkBelt. `BP_Belt.CreateBeltFromPath` appelle `OnPortLinked` sur InPort et sur OutPort si l'objet
  implémente BPI_Port. Le câblage est cohérent.
- **BP_Extractor** : BeginPlay lance deux timers. Le premier (ExtractionIntervalSeconds) déclenche ExtractItem
  (Branch bRequiresMana → ConsumeMana, sinon IncrementeItem). Le second (0,2 s) déclenche PushItem
  (si number > 0, TryPushItem sur le ChildActor BP_OutputPort). bRequiresMana vaut faux par défaut. Je n'ai pas trouvé de rupture.
- **Log de l'éditeur** :
  - Avant ADR-041 (t≈1352–1358 s), les erreurs se répètent toutes les 0,2 s : « Attempted to access BP_Belt_C_0 via property Belt,
    but BP_Belt_C_0 is not valid (pending kill) », puis « Accessed None ... property Belt ». Le port gardait une référence
    vers un belt détruit (démolition ou remplacement), et l'extracteur poussait bien vers ce port.
  - Après ADR-041 (PIE à t≈1714, 1729, 1764, 1894 s), il n'y a plus aucune Blueprint Runtime Error. Il ne reste que l'avertissement
    « AttachTo: Spline is not static, cannot attach SplineMesh » sur BP_Belt, qui concerne l'affichage.
  - `BPC_GridPlacer` n'a pas compilé à t≈1856 s (« Could not find a function named RefundBuilding »), puis a été recompilé à t≈1891 s.
    Ce fichier est en cours d'édition par un autre agent.

## Décision
Je n'ai fait aucune modification à l'aveugle. La garde ADR-041 est conservée telle quelle : elle remet proprement le port à zéro
quand son belt a été détruit.

## Réalisation
Aucune modification d'asset, aucune compilation, aucune sauvegarde.
Pistes restantes, hors du périmètre que je pouvais modifier :
1. `BPC_GridPlacer` (édité par l'autre agent) : vérifier que `BeltStartPort` et `BeltEndPort` sont bien les acteurs port
   (BP_Input/OutputPort, qui implémentent BPI_Port) et non le bâtiment. Sinon, `OnPortLinked` n'est jamais appelé et la garde
   renvoie faux sans aucun message. Vérifier aussi que la démolition (ADR-039/042) et AutoLinkBelt ne détruisent pas
   le belt fraîchement relié.
2. Mesurer en PIE : ajouter un Print de `Belt`/`LinkIsValid` dans `BP_OutputPort.TryPushItem` pour savoir si le port
   reste lié après la pose.
3. Vérifier l'affichage des items sur le belt (C++ ABeltConveyor/AddItemOnBelt, InstancedStaticMesh) et l'avertissement AttachTo
   sur SplineMesh, au cas où les items circulent mais ne sont pas visibles.
