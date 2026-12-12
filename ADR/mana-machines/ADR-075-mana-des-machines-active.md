# ADR-075 — Activation du mana des machines (100 au départ) et vérification de la recharge

- **Statut** : partiel (valeurs par défaut implémentées, non testé en jeu ; correctifs de graphe et jauge à faire à la main)
- **Date** : 2026-12-11
- **Fonctionnalité** : mana des machines (`ADR/mana-machines/`)
- **Tâches roadmap** : M15, M05
- **Complète** : ADR-023, ADR-029, ADR-035

## Contexte

Le GDD fixe une réserve de 100 mana par machine, rechargée par le joueur avec la rune Transfert d'énergie (25 mana/s, sans perte).
Ce qui existe déjà :
- `BP_BaseFactory` : `ManaStorage` (100), `MaxManaStorage` (100), `bRequiresMana` (faux), `ConsumeMana`, `ReceiveMana` (ADR-023) ;
- le craft de `BP_IO_Factory` consomme du mana et relance après recharge (ADR-035) ;
- l'extracteur consomme du mana (ADR-023, ADR-058) ;
- `BP_Staff.TransferToMachine` (ADR-029) ;
- `BP_FortuneGenerator` envoie 10 mana/s à la machine la plus proche (ADR-038).

Personne n'avait vérifié que la machine reçoit bien le mana (M05), et `bRequiresMana` était resté à faux partout.

## Décision

1. **`bRequiresMana` = vrai par défaut dans `BP_BaseFactory`**. Toutes les classes filles en héritent : `BP_Extractor`, `BP_IO_Factory`, `BP_Furnace`, `BP_Forge` et `BP_Sawmill`.
2. **`ManaStorage` vaut 100 au départ** (inchangé, égal à `MaxManaStorage`). Une machine posée fonctionne donc tout de suite, comme les « 100 de base » du GDD : 10 crafts ou extractions à 10 mana avant la première recharge. Avec une réserve de 0, chaque nouvelle machine resterait inerte jusqu'à sa première recharge, ce qui serait déroutant tant que l'interface ne montre pas le mana.
3. **Exclusions par héritage** : `BP_FortuneGenerator` et `BP_BasicStorage` héritent directement d'`Actor`, pas de `BP_BaseFactory`. Ils n'ont pas `bRequiresMana` et ne consomment rien. Il n'y a rien à régler.

## Réalisation

### Vérification de la chaîne (lecture des graphes par export T3D depuis Python)

- `BP_Staff.TransferToMachine` : `GetActiveRune == EnergyTransfer` → `Cast To BP_BaseFactory(Target)` → `Now - LastTransferTime >= TransferInterval` (0,2 s) → `GetComponentByClass(BPC_Mana)` sur Owner → `TrySpend(TransferChunk = 5)` → Branch(Success).
  - Branche vraie : `ReceiveMana(TransferChunk)` sur la machine, puis `Set LastTransferTime`. Résultat : 25 mana/s, et le chaînage est correct.
  - Branche fausse : `PrintString` (debug).
- `BP_BaseFactory.ReceiveMana` : `ManaStorage = FClamp(ManaStorage + Amount, 0, MaxManaStorage)`. Le plafond fonctionne.
- **Défaut constaté (perte de mana)** : `TransferToMachine` **ne vérifie pas si la machine est pleine**. Le joueur paie 5 mana par `TrySpend`, puis `ReceiveMana` écrête la valeur. Le mana du joueur est donc perdu tant qu'il vise une machine pleine, ce qui contredit le « sans perte » du GDD. Ce graphe n'a pas été corrigé (voir *Reste à faire*).
- Relance après recharge :
  - craft (`BP_IO_Factory`) : un override `Event ReceiveMana` appelle `TryStartCraft` (ADR-035). Rien à modifier.
  - extracteur : `BP_Extractor` **ne surcharge pas** `ReceiveMana`. L'extraction est cadencée par `K2_SetTimerDelegate` (`ExtractionIntervalSeconds`), et le graphe contient deux `SetTimer` dont le `bLooping` n'est pas à vrai dans le T3D. La minuterie semble donc se réarmer elle-même dans l'enchaînement de `ExtractItem`. Si le réarmement se trouve **après** le Branch `ConsumeMana → Success` et que la branche fausse n'est pas reliée, une extraction refusée faute de mana arrête la minuterie, et l'extracteur ne repart pas après une recharge. Ce point n'a pas pu être confirmé dans le temps imparti. Il faut le vérifier dans l'éditeur (voir *Reste à faire*).

### Modifications

- `/Game/Blueprint/Factory/BP_BaseFactory` : CDO `bRequiresMana` = **true**, `ManaStorage` = 100 (inchangé). Compilé et sauvegardé.
- `/Game/Blueprint/Factory/BP_Extractor` : aucun changement de contenu. Il a été recompilé et sauvegardé pour figer l'héritage (`bRequiresMana` = true, `ManaStorage` = 100 sur le CDO).
- `BP_IO_Factory`, `BP_Furnace`, `BP_Forge`, `BP_Sawmill` : **non sauvegardés**, car ils appartiennent à un autre agent. Leur CDO hérite déjà de la nouvelle valeur (lecture : `bRequiresMana` = True, `ManaStorage` = 100), puisque la valeur n'y est pas surchargée.
- Les instances déjà posées dans un niveau gardent leur valeur si elle a été surchargée par instance. Sinon, elles héritent elles aussi.

### Pourquoi pas plus

L'API Python de l'éditeur (UE 5.7) permet de **lire** un graphe en l'exportant en T3D. En revanche, elle ne donne aucun moyen d'ajouter des nœuds ou des liaisons à un graphe Blueprint : `EdGraph.Nodes` est protégé et il n'existe pas de bibliothèque de nœuds K2. Elle ne permet pas non plus de modifier l'arbre d'un Widget Blueprint de façon fiable. Les correctifs de graphe et les jauges sont donc décrits ci-dessous pour être faits à la main.

## Reste à faire

1. **Transfert sans perte (`BP_Staff.TransferToMachine`)** : insérer un contrôle entre le Branch d'intervalle (sortie vraie) et `GetComponentByClass` :
   - `Room = AsBPBaseFactory.MaxManaStorage - AsBPBaseFactory.ManaStorage` ;
   - `Branch(Room > 0)`. Sur faux : ne rien faire. Le transfert s'arrête et ne prélève rien au joueur.
   - `Amount = Min(TransferChunk, Room)`, à utiliser **à la fois** pour `TrySpend` et pour `ReceiveMana` (au lieu de `TransferChunk`).
   - Retirer le `PrintString` de debug sur l'échec de `TrySpend`.
2. **Relance de l'extracteur** : ouvrir l'EventGraph de `BP_Extractor`, puis suivre `ExtractItem` → `Branch(bRequiresMana)` → `ConsumeMana` → `Branch(Success)`.
   - Si la minuterie est réarmée uniquement sur la branche vraie, relier aussi la branche fausse au réarmement. L'extracteur réessaie alors toutes les `ExtractionIntervalSeconds`, ce qui ne coûte rien puisque `ConsumeMana` échoue sans rien retirer.
   - Autre solution : ajouter un override `Event ReceiveMana` qui reproduit le corps du parent (`Set ManaStorage = Clamp(ManaStorage + Amount, 0, MaxManaStorage)`, de préférence via *Add Call to Parent Function*), puis relance la minuterie si elle n'est pas active (`IsTimerActiveByHandle`).
3. **Jauge de mana des machines** :
   - `WBP_BaseFactoryWidget` (`/Game/Widgets/Factory/`, hérité par `WBP_IO_Factory`) et `WBP_Extractor` : ajouter un `ProgressBar` `PB_MachineMana` (Fill Color bleu, par exemple `(0.1, 0.35, 1.0)`) et un `TextBlock` `TXT_MachineMana`. Les deux sont « Is Variable ».
   - Ajouter une variable `ManaRefreshTimer` (Timer Handle) et une fonction `RefreshMachineMana` :
     - si `IsValid(Machine)` : `Percent = ManaStorage / MaxManaStorage` et `Text = Format("{0} / {1}", Round(ManaStorage), Round(MaxManaStorage))` ;
     - sinon : `ClearAndInvalidateTimerByHandle(ManaRefreshTimer)`.
   - Dans `DisplayWidget` (ouverture, pas `Construct`, cf. ADR-050) : `RefreshMachineMana`, puis `Set Timer by Function Name("RefreshMachineMana", 0.2, Looping)` → `Set ManaRefreshTimer`.
   - À la fermeture ou dans `Destruct` : `ClearAndInvalidateTimerByHandle(ManaRefreshTimer)`.
   - Dans `WBP_IO_Factory`, vérifier que l'override de `DisplayWidget` appelle le parent, sinon la jauge héritée ne se met pas à jour.
4. **Tester en jeu** :
   - Poser une forge ou un extracteur : la machine démarre avec 100 mana et s'arrête après 10 crafts ou extractions.
   - Avec la rune Transfert d'énergie, la recharger : comptez environ 4 s pour 100 mana, et le mana du joueur doit baisser d'autant.
   - Vérifier que la machine repart d'elle-même.
   - Machine pleine : le mana du joueur ne doit plus baisser (après le point 1).
   - Vérifier que le générateur de fortune et les coffres ne demandent pas de mana.
5. Prévoir un indicateur « manque de mana » dans l'UI (état machine dédié), déjà signalé par ADR-035.

## Réalisation 2 (2026-12-11)

### Point 1 — transfert sans perte (`/Game/Blueprint/Tool/BP_Staff`, fonction `TransferToMachine`) : fait

Compilé et sauvegardé. Le graphe a été modifié par l'éditeur (Python/MCP), sans toucher à `BP_FirstPersonCharacter`. Après le Branch d'intervalle (0,2 s) et le `Cast To BP_BaseFactory` existants :
- `Place = AsBPBaseFactory.MaxManaStorage - AsBPBaseFactory.ManaStorage` ;
- nouveau `Branch(Place > 0)`. Sur faux : rien (ni `TrySpend`, ni `ReceiveMana`, ni `Set LastTransferTime`) ;
- sur vrai : `Cast To BPC_Mana` existant, puis `Montant = min(min(TransferChunk, Place), BPC_Mana.CurrentMana)` ;
- ce même `Montant` alimente `TrySpend(Amount)` **et** `ReceiveMana(Amount)` (il remplace `TransferChunk` sur les deux). Le joueur paie donc exactement ce que la machine reçoit ;
- si la cible n'est pas une `BP_BaseFactory`, le cast échoue et rien ne se passe (inchangé).

Fonctions de `BPC_Mana` : `TrySpend(Amount) -> Success` et `AddMana`. Il n'y a pas de `ConsumeMana` sur le joueur ; `TrySpend` est la bonne fonction. Variable lue : `CurrentMana`.
Non fait : le `PrintString` « Pas assez de mana » sur l'échec de `TrySpend` est conservé (la suppression de nœud n'est pas possible en batch). Il ne peut plus se déclencher que si `TrySpend` échoue malgré le plafonnement, donc quasi jamais.

### Point 2 — relance de l'extracteur (`/Game/Blueprint/Factory/BP_Extractor`) : aucune modification nécessaire

L'hypothèse de l'ADR (minuterie qui s'arrête) est **infirmée** par la lecture du graphe :
- `BeginPlay` arme `Set Timer by Event` avec `ExtractionIntervalSeconds` et **`bLooping = true`**, et un second `Set Timer by Event` (0,2 s, `bLooping = true`, c'est la boucle de poussée vers le port de sortie, `PushItem`) ;
- `ExtractItem` ne réarme rien : `HasRoomFor` -> `Branch(bRequiresMana)` -> `ConsumeMana` -> `Branch(Success)` -> `EnsureStorageItem` -> `IncrementeItem`. La branche fausse (pas de mana, ou pas de place) s'arrête simplement sans toucher à la minuterie.
- La minuterie bouclée rappelle donc `ExtractItem` à chaque intervalle, et dès que `ReceiveMana` a rempli `ManaStorage`, `ConsumeMana` réussit et l'extraction reprend. Un override de `ReceiveMana` (et un second timer) serait inutile, voire risqué (double cadence). Rien n'a été modifié, ni recompilé.
- Seule réserve à confirmer en jeu : les nœuds `Create Event` des deux timers doivent bien pointer vers `ExtractItem` / `PushItem` (la fonction liée n'est pas visible dans l'inspection des broches).

### Comment tester

1. Poser un extracteur (100 mana), le laisser s'arrêter après 10 extractions (mana à 0).
2. Rune Transfert d'énergie sur l'extracteur : le mana du joueur baisse de 5 toutes les 0,2 s et l'extraction reprend d'elle-même, sans autre action.
3. Viser une machine pleine (100/100) : le mana du joueur ne baisse plus.
4. Viser une machine à 98/100 : un seul transfert de 2 (joueur -2, machine 100/100), puis plus rien.
5. Joueur à 3 mana, machine vide : transfert de 3, le joueur tombe à 0, jamais négatif.
6. Viser un coffre ou le générateur de fortune : aucun prélèvement.

Reste à faire : le point 3 (jauge de mana, widgets), traité par un autre agent.
