# ADR-069 — Barre de progression du craft dans l'interface machine (WBP_IO_Factory)

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-11
- **Fonctionnalité** : machines (`ADR/machines-forge-scierie/`)
- **Tâches roadmap** : M09, M10
- **Complète** : ADR-050, ADR-068

## Contexte

Les machines (fonderie, forge, scierie : `BP_IO_Factory`, enfant de `BP_BaseFactory`) ont une progression de craft interne, mais l'interface `WBP_IO_Factory` n'affichait que la case d'entrée et la case de sortie.

Voici comment la progression est stockée dans `BP_BaseFactory` :
- `TryStartCraft` (base) passe `MachineState` à 1 (`NewEnumerator1`, en cours) et pose `LastUpdateTime`. Il invalide l'ancien `TimerHandle`, puis lance `Set Timer by Event` (non bouclé) pour une durée de `BaseCraftTime / Speed`. À la fin, le timer déclenche `Event StartCraft` : `BP_IO_Factory` y crée l'objet, repasse l'état à 0 et relance `TryStartCraft`. Le handle est rangé dans `TimerHandle`.
- `UpdateCraftState` (changement de vitesse) accumule la progression dans `Progress` à l'aide de `GetCurrentProgess`, puis relance le timer pour le temps restant.
- La variable `Progress` n'est jamais remise à 0 à la fin d'un craft. `GetCurrentProgess` (Progress + temps écoulé × Speed / BaseCraftTime) ne convient donc pas pour l'interface.
- `E_Machine_State` : 0 inactif, 1 en cours, 2 bloqué. Une 4e valeur `NewEnumerator3` existe : `UpdateCraftState` la traite comme 1.

Contraintes de mise en page : `WBP_IO_Factory` hérite de `WBP_BaseFactoryWidget` et remplit seulement ses NamedSlots (`Input_NamedSlot` en x=480, `Output_NamedSlot` en x=888, y=380). Le parent fournit déjà un NamedSlot `FactoryState` (x=676, y=324, 164×36), placé entre les deux cases, juste au-dessus. L'outil d'automatisation ne sait pas poser de contenu dans un NamedSlot hérité (PARENT_NOT_FOUND).

## Décision

1. **Lecture de la progression par le timer handle** : on ajoute à `BP_BaseFactory` une fonction **pure** et publique `GetCraftProgressRatio` qui ne touche pas à la logique existante.
   - `Ratio = Clamp(Elapsed / Max(Elapsed + Remaining, 0.001), 0, 1)`, avec `Get Timer Elapsed/Remaining Time by Handle(TimerHandle)`.
   - `State = MachineState`.
   - Si aucun timer n'est actif (handle invalide), les deux valeurs valent -1 et le ratio est ramené à 0. On obtient bien « 0 si pas de craft ».
   - Le widget n'accède donc ni au `TimerHandle` ni à `MachineState` de la machine en direct.
2. **Emplacement de l'UI** : le NamedSlot `FactoryState` du parent reçoit un `Overlay` qui contient une `ProgressBar` (remplissage orange) et, par-dessus, un `TextBlock` centré (Roboto Bold 10) pour l'état.
   - Comme le designer ne peut pas être piloté sur un NamedSlot hérité, ces widgets sont construits une seule fois, au premier affichage, avec `Construct Object from Class`. On utilise ensuite `FactoryState.SetContent`.
   - Les références sont gardées dans `CraftProgressBar` et `CraftStateText`.
3. **Mise à jour par timer de widget**, sans Tick :
   - Un timer bouclé de 0,1 s (`CraftProgressTimer`) est démarré au **DisplayWidget**, à la fin de la chaîne où les refs machine sont posées (ADR-050), et non au Construct.
   - Il est arrêté dans `Exit Cleanup` (fermeture) et dans `Event Destruct`.
4. **Robustesse** : `UpdateCraftProgress` vérifie `IsValid(CraftProgressBar)`, puis `IsValid(IO_FactoryRef)`. Si la machine est invalide, Percent vaut 0 et le texte « En attente » s'affiche, sans erreur Accessed None.

## Réalisation

**BP_BaseFactory** (`/Game/Blueprint/Factory/BP_BaseFactory`) : ajout de la fonction pure `GetCraftProgressRatio` → `Ratio` (double), `State` (E_Machine_State). Rien d'autre n'a changé. Le Blueprint est compilé et sauvegardé.

**WBP_IO_Factory** (`/Game/Widgets/Factory/WBP_IO_Factory`), compilé et sauvegardé :
- Variables (catégorie `CraftProgress`) : `CraftProgressBar` (ProgressBar), `CraftStateText` (TextBlock), `CraftProgressTimer` (TimerHandle).
- `StartCraftProgress` (custom event) :
  - si `CraftProgressBar` n'est pas valide, construit Overlay + ProgressBar + TextBlock, les ajoute à l'Overlay (`AddChildToOverlay`), centre le texte verticalement, puis appelle `SetJustification(Center)`, `SetFont` (Roboto Bold 10), `SetFillColorAndOpacity` (1, 0.55, 0.1) et `FactoryState.SetContent(Overlay)` ;
  - ensuite, dans tous les cas : `Clear and Invalidate Timer by Handle(CraftProgressTimer)`, `Set Timer by Event(UpdateCraftProgress, 0.1, Looping)`, stockage du handle, puis un premier appel immédiat à `UpdateCraftProgress`.
- `UpdateCraftProgress` (custom event) :
  - si la barre et `IO_FactoryRef` sont valides : `SetPercent(GetCraftProgressRatio.Ratio)`, puis `Switch on E_Machine_State` → texte « En attente » (0), « En cours » (1 et 3), « Bloqué : sortie pleine » (2) ;
  - si la machine est invalide : `SetPercent(0)` et « En attente ».
- `StopCraftProgress` (custom event) : `Clear and Invalidate Timer by Handle(CraftProgressTimer)`.
- Branchements :
  - `Event DisplayWidget` : appel de `StartCraftProgress` après `Add to Viewport` (fin de la chaîne existante) ;
  - `Exit Cleanup` : appel de `StopCraftProgress` après `SetSubscriptions(false)` ;
  - `Event Destruct` : appel de `StopCraftProgress` avant la branche existante (retrait d'ActionsPanel).

**Non modifiés** : BP_BasicStorage, le widget de stockage, WBP_InventorySlot, `TryStartCraft` et `StartCraft`.

**Limites et points à vérifier** :
- Après un changement de vitesse (`UpdateCraftState`), le timer est relancé pour le temps restant : la barre repart de 0 sur la fin du craft. Pour corriger, il faudrait combiner `Progress`, à condition que la base le remette à 0 à chaque nouveau craft.
- L'état 2 n'affiche pas de barre pleine, car le timer est terminé (Percent = 0). Seul le texte indique le blocage.
- Le texte de l'état `NewEnumerator3` est supposé (« En cours ») : à confirmer avec le nom d'affichage de l'énum.
- La taille du NamedSlot `FactoryState` (164×36) est définie dans le parent. Si elle ne convient pas, il faut l'ajuster dans `WBP_BaseFactoryWidget`.

**Test manuel** : en PIE, ouvrir une fonderie ou une scierie, déposer un minerai valide. La barre doit se remplir de 0 à 1 pendant `BaseCraftTime / Speed`, avec « En cours », puis revenir à 0 au craft suivant. Remplir la sortie pour voir « Bloqué : sortie pleine ». Fermer puis rouvrir l'interface : pas de timer en double ni d'erreur dans le Message Log.
