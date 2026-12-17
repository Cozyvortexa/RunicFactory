# ADR-130 — Infobulle avec le nom de l'item au survol d'une case d'inventaire

- **Statut** : implémenté ; texte des infobulles et bascule du délai vérifiés en Play par script ; **affichage à l'écran et essai à la souris non faits**
- **Date** : 2026-12-16
- **Fonctionnalité** : inventaire (`ADR/inventaire/`)
- **Tâches roadmap** : M06, M09
- **Complète** : ADR-056, ADR-065, ADR-066, ADR-117, ADR-127

## Contexte

Plusieurs items n'ont pas d'icône (bâton, coffre, convoyeurs, machines, pylône…) et sont impossibles à identifier dans une case. Demande : le nom de l'item après 0,5 s de survol, comme dans l'Explorateur Windows.

Toutes les cases concernées sont des `WBP_InventorySlot` : entrées des TileViews (inventaire joueur, grille joueur des machines, coffre) et `InputSlot` / `OutputSlot` de `WBP_IO_Factory`. Le générateur de fortune ouvre `WBP_StorageWidget`. Un seul widget est donc à modifier.

## Décision

- **Infobulle native Slate** (`SetToolTipText`) sur la case. Slate gère l'apparition, la position, la disparition en fin de survol, et ne met pas à jour les infobulles pendant un glisser. Aucun widget ajouté dans la hiérarchie, aucun événement de clic ou de dépôt touché.
- Le texte est posé **par les deux chemins qui posent déjà l'icône** (`OnListItemObjectSet` et `Manual Fill`). Quantité 0 ou item `None` : texte vide, donc pas d'infobulle. Il n'est réécrit que s'il change, pour ne pas recréer l'infobulle à chaque rafraîchissement.
- **Source unique du nom** : la map `WBP_IO_Factory.ItemLabels` (ADR-127), lue dans les défauts de classe. Sinon l'ID brut. `DT_Items.ItemName` est identique à l'ID (pas de nom français), il n'est donc pas une source utile.
- **Délai** : le délai Slate est global (`Slate.ToolTipSummonDelay`, 0,15 s par défaut). La case le passe à 0,5 à `OnMouseEnter` et le remet à 0,15 à `OnMouseLeave`, ou à `Destruct` si elle était survolée. Les autres infobulles gardent 0,15 s.

## Réalisation

**`/Game/Widgets/WBP_InventorySlot`** (compilé, sauvegardé)
- Variables `TooltipLabel` (string), `bTooltipDelaySet` (bool).
- Fonction `SetSlotTooltip(ItemId, Count)` : libellé via `ItemLabels`, sinon ID ; vide si `Count <= 0` ou `None` ; `SetToolTipText` seulement si différent.
- Fonction `RefreshListTooltip` : `SlotData` et `OwnerInventory` valides → `GetItemAt(SlotIndex)` → `SetSlotTooltip`, sinon vide.
- `EventGraph` : appel inséré après `SetQuantityText` dans les deux chemins de remplissage ; événements `OnMouseEnter`, `OnMouseLeave`, `Destruct` pour le délai.
- `OnMouseButtonDown`, `OnDragDetected`, `OnDrop`, `HandleDrop`, `HandleRightClick`, `CanAcceptDrop` : non modifiés.

**`/Game/Widgets/Factory/WBP_IO_Factory`** (compilé, sauvegardé)
- `ItemLabels` complétée, entrées existantes inchangées : Plaque de fer, Bobine de cuivre, Engrenage, Bâton omni, Coffre, Convoyeur, Convoyeur niveau 2, Convoyeur niveau 3, Extracteur, Fonderie, Forge, Scierie, Laveuse, Générateur de fortune, Pylône de mana, Générateur de mana.

Copies d'avant modification : `Saved/Temp/ADR130_backup/` (supprimables).

### Vérifié (en Play, par appels Python, autosave arrêtée)

| Essai | Résultat (`ToolTipText` lu sur la case) |
|---|---|
| Remplissage liste, inventaire joueur, cases 0 à 9 | « Bâton omni », « Pierre », « Bois », « Planche », « Lingot de fer », « Lingot de cuivre », « Plaque de fer », « Bobine de cuivre », « Engrenage », « Pierre taillée » |
| Item sans icône `ManaPylon` | « Pylône de mana » |
| Item absent de la map (`ZzUnknownItem`, factice) | « ZzUnknownItem » |
| Case vide (liste et `Manual Fill`) | texte vide |
| `Manual Fill` avec item conservé mais quantité 0 | texte vide |
| `InputSlot` et `OutputSlot` de `WBP_IO_Factory` : remplis puis vidés | « Pylône de mana », puis vide |
| `WBP_StorageWidget` (`OpenStorage`), objets des deux TileViews passés à une case | noms corrects, case vide sans texte |
| `OnMouseEnter` / `OnMouseLeave` appelés | délai 0,5 puis 0,15 |
| `OnMouseEnter` puis `Destruct` | délai 0,5 puis 0,15 |
| Après arrêt du Play | délai 0,15, aucun package ni niveau modifié non sauvegardé |

`Autosave_0.sav` (6086 octets) et `Manuel.sav` (3253 octets) : même taille et même mtime avant et après.

Les essais sur les cases ont appelé les événements de remplissage sur des instances créées par script (les TileViews ne généraient pas leurs entrées dans ce Play piloté à distance). Les appels sur les cases d'un `WBP_IO_Factory` non affiché ont loggé des `Accessed None` sur `imageSlot` / `TextBox` (widget non construit, artefact de l'essai).

## Limites

- **Jamais vu à l'écran** : ni l'apparition de l'infobulle, ni le ressenti des 0,5 s, ni le comportement avec le mode d'entrée du jeu.
- **Non testés à la souris** : disparition en fin de survol, pendant et après un glisser, à la fermeture d'une fenêtre ; glisser-déposer, clic droit, Maj+glisser, filtre Bois. Leur code n'est pas modifié, mais ils n'ont pas été rejoués. « Pas d'infobulle pendant un glisser » repose sur le comportement de Slate, non observé.
- Le générateur de fortune n'a pas été ouvert lui-même : déduit de sa dépendance à `WBP_StorageWidget`, qui a été essayé.
- Non testés : jeu en pause, build empaqueté.
- Le délai est une variable console globale : en PIE, elle vaut 0,5 aussi pour l'éditeur tant qu'une case est survolée. La valeur de retour 0,15 est écrite en dur.

## Reste à faire

- Essai à la souris : survol 0,5 s sur les cinq types de cases, case vide, glisser, clic droit, Maj+glisser, Bois dans le générateur, fermeture de fenêtre pendant le survol.
- Tout nouvel item : ajouter son nom français dans `WBP_IO_Factory.ItemLabels`.
