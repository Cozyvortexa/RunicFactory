# ADR-096 — Sauvegarde du joueur, touches et sauvegarde automatique

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-12
- **Fonctionnalité** : sauvegarde (`ADR/sauvegarde/`)
- **Tâches roadmap** : M25
- **Complète** : ADR-091, ADR-094

## Contexte
ADR-091 a posé le sous-système `URunicSaveSubsystem` (valeurs globales, délégués `OnBeforeSave` / `OnLoadFinished`, `StartAutosave`) et ADR-094 le menu `WBP_SaveMenu`, en laissant au personnage le soin de brancher les données du joueur, les touches et l'autosave. Le joueur (`BP_FirstPersonCharacter`) n'implémente pas `ISaveableActor` : il ne doit pas être détruit puis recréé au chargement, ses données passent donc par les valeurs globales. Le développeur a autorisé exceptionnellement la modification du personnage pour cette tâche (ajouts uniquement, aucun nœud existant supprimé ni déplacé).

## Décision
### Données du joueur (valeurs globales)
| Clé | Valeur | Écriture / lecture |
|---|---|---|
| `Player.Inventory` | `SaveInventoryToText(Inventory)` | `LoadInventoryFromText`, seulement si la clé existe (`HasGlobalValue`) pour ne jamais vider l'inventaire par erreur |
| `Player.Mana` | `SaveFloat(Mana.CurrentMana)` | `LoadFloat` (défaut = mana actuelle) puis `AddMana(chargée - actuelle)` : `AddMana` borne la valeur et déclenche `OnManaChanged`, donc la barre se met à jour sans toucher à `BPC_Mana` |
| `Player.Location` | `SaveVector(GetActorLocation)` | `LoadVector` (défaut = position actuelle), `SetActorLocation` avec `bSweep = faux` et `bTeleport = vrai` |
| `Player.Rotation` | `Conv_RotatorToString(GetActorRotation)` | `Conv_StringToRotator`, `SetActorRotation` seulement si `OutIsValid` |

Seul le composant `Inventory` (inventaire principal) est sauvegardé ; `HotBar_storage` ne l'est pas (hors demande).
Toute la logique est protégée par `IsValid` (sous-système, `Inventory`, `Mana`, `PlayerInventoryWidget`) et le handler de chargement ne fait rien si `bSuccess` est faux.
Rafraîchissement après chargement : `InventoryComponent` diffuse `OnInventoryChanged` (hotbar), et `RefreshInventory(Inventory)` est rappelé sur `PlayerInventoryWidget` s'il est valide (même fonction que `OpenInventory`).

### Touches (Enhanced Input, comme le reste du personnage)
Le personnage utilise des `EnhancedInputAction` mappées dans `/Game/Input/IMC_Default` (aucun nœud Input Key). F5, F9 et F10 étaient libres (vérifié dans les 39 mappings). Trois actions digitales ont été créées et mappées avec le déclencheur `InputTriggerPressed` :
| Touche | Action | Effet |
|---|---|---|
| F5 | `IA_QuickSave` | `SaveToSlot "Manuel"` (si sous-système valide) |
| F9 | `IA_QuickLoad` | `LoadFromSlot "Manuel"` seulement si `DoesSaveExist "Manuel"` |
| F10 | `IA_SaveMenu` | ouvre `WBP_SaveMenu` ; ne crée pas de doublon : si `SaveMenuWidget` est valide **et** `IsInViewport`, rien ; sinon `Create Widget` + `Add to Viewport` |

La vérification `IsInViewport` est nécessaire car `CloseMenu` (ADR-094) fait `RemoveFromParent` sans vider la référence : un simple `IsValid` empêcherait de rouvrir le menu.

### Autosave
Au `BeginPlay`, `StartAutosave(300, 3)` : 5 minutes, slots `Autosave_0..2` en rotation.

## Réalisation
Assets créés : `/Game/Input/Actions/IA_QuickSave`, `IA_QuickLoad`, `IA_SaveMenu` ; trois mappings ajoutés à `IMC_Default` (aucun existant modifié).

`BP_FirstPersonCharacter` (EventGraph, uniquement des ajouts ; compilé, 0 erreur, 0 avertissement, sauvegardé) :
- Variable `SaveMenuWidget` (`UserWidget`, privée, catégorie Save).
- BeginPlay : nouvelle sortie `then_2` du `Sequence` existant (les chemins `then_0` et `then_1` sont inchangés) vers `GetSaveSubsystem` -> `Bind Event to On Before Save` (`OnBeforeSaveHandler`) -> `Bind Event to On Load Finished` (`OnLoadFinishedHandler`) -> `StartAutosave(300, 3)`. Le nœud `Bind Event` d'un délégué dynamique ajoute sans doublon (`AddUnique`) et le `BeginPlay` ne s'exécute qu'une fois par instance : pas de double liaison.
- Événement `OnBeforeSaveHandler` : branches `IsValid` puis `SaveInventoryToText` + 4 `SetGlobalValue` (Inventory, Mana, Location, Rotation).
- Événement `OnLoadFinishedHandler(bSuccess)` : lecture des 4 clés comme décrit ci-dessus, `RefreshInventory`, `AddMana`, `SetActorLocation`, `SetActorRotation`.
- Trois nœuds `EnhancedInputAction` (IA_QuickSave, IA_QuickLoad, IA_SaveMenu) avec leurs branches et appels.

## Reste à faire
- Test en jeu : F5, déplacement, F9 (position, rotation, mana et inventaire restaurés, barre de mana et hotbar à jour) ; F10 deux fois de suite (un seul menu) puis fermeture et réouverture ; autosave après 5 minutes (`Autosave_0` apparaît).
- Vérifier que la hotbar visuelle se rafraîchit bien via `OnInventoryChanged` ; sinon appeler sa fonction de rafraîchissement (`HotBarWidget` n'est jamais renseigné dans le personnage actuel).
- Sauvegarder aussi `HotBar_storage` (clé `Player.HotBar`) si la hotbar doit être restaurée ; la rotation de contrôle (caméra, pitch) n'est pas sauvegardée, seule celle de l'acteur l'est.
- Après `LoadFromSlot`, l'objet tenu (`ObjectInHand`, bâton) n'est pas recréé : non concerné car le joueur n'est pas détruit.
- Échap reste lié à `IA_CancelPlacement` ; le menu de sauvegarde n'est ouvert que par F10 (ADR-094 proposait Échap).
