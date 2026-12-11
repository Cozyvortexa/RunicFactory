# ADR-046 — Items invisibles en transit sur les tapis : meshes ADR-034 conformes, piste échelle Z du spline de BP_Belt

- **Statut** : correctif écrit en C++, à compiler (éditeur fermé)
- **Date** : 2026-12-10
- **Fonctionnalité** : assets d'items (`ADR/assets-items/`)
- **Tâches roadmap** : R12, M11
- **Corrige** : ADR-034 (effet de bord sur l'affichage des items en transit)

## Contexte
En jeu, les items ne sont plus visibles en transit sur les tapis (BP_Belt, enfant de `AABeltConveyor`). Le rendu est fait par `UItemManager` : une ISM par mesh, `FItemBase.mesh` (colonne `mesh` de DT_Items) placée à `GetTransformAtDistanceAlongSpline` (échelle de la spline comprise). Ce matin, l'ADR-034 a lié `mesh`/`Icone` de 11 lignes de DT_Items aux assets `/Game/Asset/Items/SM_Item_<Nom>`. Avant, tous les items utilisaient `/Game/Asset/Minecraft`. Piste à vérifier : un mesh mal importé (échelle, matériau, pivot).

## Cause
**Les meshes de l'ADR-034 ne sont pas en cause.** Mesures faites dans l'éditeur (`inspect_object` objectKind=mesh) :

| Mesh | Taille X×Y×Z (uu) | Pivot | LOD / tris | Matériau slot 0 |
|---|---|---|---|---|
| SM_Item_Stone | 40 × 33,8 × 23,4 | centre de la base (z 0→23,4) | 1 / 212 | M_Item_Stone |
| SM_Item_Wood | 46,8 × 20,9 × 19,6 | base | 1 / 336 | M_Item_Wood |
| SM_Item_IronOre | 34 × 28,6 × 23,0 | base | 1 / 258 | M_Item_IronOre |
| SM_Item_CopperOre | 34 × 27,1 × 22,4 | base | 1 / 366 | M_Item_CopperOre |
| SM_Item_IronIngot | 45 × 20 × 12,2 | base | 1 / 228 | M_Item_IronIngot |
| SM_Item_CopperIngot | 45 × 20 × 12,2 | base | 1 / 228 | M_Item_CopperIngot |
| SM_Item_CutStone | 40 × 30 × 15 | base | 1 / 148 | M_Item_CutStone |
| SM_Item_Plank | 50 × 12 × 4 | base | 1 / 340 | M_Item_Plank |
| SM_Item_IronPlate | 45 × 30 × 3,6 | base | 1 / 288 | M_Item_IronPlate |
| SM_Item_CopperCoil | 30 × 28,5 × 25 | base | 1 / 476 | M_Item_CopperCoil |
| SM_Item_Gear | 34,7 × 34,7 × 9,2 | base | 1 / 384 | M_Item_Gear |

Tous respectent R00 (≈ 40–50 uu, pivot au centre de la base, à plat), un seul slot et un matériau M_Item_* présent. `validate_assets` sur `/Game/Asset/Items` (avec materialUsage) : 33 assets chargés, aucun flag d'usage manquant.

Ancien mesh de référence `/Game/Asset/Minecraft` : cube de **200 × 200 × 200 uu**, pivot **au centre** (−100→+100), Nanite, 2 slots (Grass, Grass_Perfil). Les nouveaux items sont donc **~5× plus petits** et posés sur leur base, au lieu de déborder de 100 uu de chaque côté de la spline.

DT_Items (`/Game/Structure/Storage/DT_Items`, struct `/Script/RunicFactory.ItemBase`) : les 11 lignes pointent bien vers des SM_Item_* valides. **Il n'existe pas de lignes `Iron` ni `Copper`** dans la table (19 lignes), contrairement à ce qu'indique le brief.

Ce qui circule : BP_Extractor2 (niveau Lvl_FirstPerson, position (−720, −995, 55)) a `Item name = IronOre`, `ExtractionIntervalSeconds = 1`. La ligne `IronOre` → `SM_Item_IronOre` (34 × 28,6 × 23 uu, M_Item_IronOre). BP_MinableArea et BP_MinableArea2 n'exposent aucune variable d'item.

**Cause probable (non confirmée en jeu)** : la combinaison des petits meshes avec le gabarit du tapis :
- le composant racine `Spline` de BP_Belt a `RelativeScale3D = (1, 1, 0.25)`. Comme l'ItemManager applique l'échelle de la spline, chaque item est **écrasé à 25 % en Z**. SM_Item_IronOre ferait alors 34 × 28,6 × **5,8 uu**, et Plank/IronPlate environ **1 uu** de haut ;
- les tuyaux (SM_Pipe_Straight : 39,7 × 100 × 25,5 uu ; SM_Pipe_Elbow : 69,9 × 69,9 × 25,5 uu, pivot à la base) enveloppent la spline. Leur matériau `Verre_Violet` est translucide (Opacity 0,5) avec un emissive violet fort (0,44/0,08/0,8).

L'ancien cube de 200 uu (50 uu de haut après écrasement, centré) sortait largement du tuyau. Les nouveaux items, aplatis à quelques uu et entièrement contenus dans un verre émissif, disparaissent visuellement.

Logique BP vérifiée, sans anomalie : BeginPlay → Parent BeginPlay → Set BeltSpline (Spline) → Set speed (BeltSpeed = 500). Tick → MoveItemsOnBelt(DeltaSeconds) → TryTransferToNextBelt → debug draw. BP_Extractor : ExtractItem / PushItem → BP_OutputPort.TryPushItem. BP_Belt compile sans erreur.

## Décision
Aucune modification des assets d'items ni de DT_Items : ils sont conformes, et toucher `BuildScale` les sortirait de R00. Ne pas modifier non plus la mise à l'échelle Z de la spline de BP_Belt à l'aveugle, car elle conditionne aussi les ISM de tuyau (enfants de `Spline`). Correctif recommandé (à valider) : neutraliser l'échelle de la spline pour les items dans `UItemManager`. Par exemple, n'utiliser que la position et la rotation de `GetTransformAtDistanceAlongSpline` avec une échelle 1 (ou une échelle par item). On peut aussi décaler les items au-dessus du fond du tuyau. En option, prévoir une échelle d'affichage « sur tapis » par item dans FItemBase.

## Réalisation
- Lecture seule : 11 SM_Item_*, Minecraft, SM_Pipe_*, Verre_Violet, DT_Items, BP_Extractor (et son instance de niveau), BP_MinableArea(2), BP_Belt (graphe et valeurs par défaut).
- Aucun asset modifié ni sauvegardé.
- Reste à faire : lire `UItemManager` (C++) pour confirmer que l'échelle de la spline est appliquée, puis faire un test en PIE avec un item avant et après le correctif.


## Correctif (2026-12-10)

Confirmé dans le code : `AABeltConveyor::MoveItemsOnBelt` place chaque item avec `BeltSpline->GetTransformAtDistanceAlongSpline(..., World)`, dont la transform monde contient l'échelle (1, 1, 0,25) de la spline. `AddItemOnBelt` utilisait `GetActorTransform()`, avec la même échelle. L'ancien cube Minecraft de 200 uu restait visible une fois écrasé ; les nouveaux items de 20 à 50 uu sont écrasés à quelques uu et disparaissent dans le tuyau translucide.

Décision : l'échelle de la spline sert aux tuyaux, pas aux items. `AABeltConveyor` reçoit :
- `GetItemTransformAtDistance(distance)` : position et rotation de la spline, échelle remplacée par `ItemScale` ;
- `ItemScale` (1,0 par défaut) et `ItemHeightOffset` (0 uu par défaut), éditables dans `BP_Belt`, pour ajuster la taille et la hauteur des items sans toucher aux meshes (R00) ni à la spline ;
- `MoveItemsOnBelt` (deux appels) et `AddItemOnBelt` utilisent cette fonction.

Les meshes restent conformes à R00. Si les items restent noyés dans le verre violet du tuyau, régler `ItemHeightOffset` dans `BP_Belt` (par exemple 5 à 10 uu) après test.

Fichiers : `Source/RunicFactory/Public/ABeltConveyor.h`, `Source/RunicFactory/Private/ABeltConveyor.cpp`, dans le même changement que l'`EndPlay` de l'ADR-045. Changement de header : fermer l'éditeur et recompiler `RunicFactoryEditor`.
