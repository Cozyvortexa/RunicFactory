# ADR-011 — Visuel du belt : tuyaux droits / coudes et supports dédupliqués

- **Statut** : implémenté
- **Date** : 2026-12-08
- **Contexte lié** : ADR-008 (construction du belt), ADR-010 (axe du L)

## Contexte

Les cas typiques sont dans la scène de référence `/Game/Level/Lvl_PipeSupportTest` (assets dans `/Game/Asset/Pipe`).

| Mesh | Géométrie (yaw 0) |
|---|---|
| `SM_Pipe_Straight` | pivot au milieu du bord +Y de la case, longueur 100 vers -Y |
| `SM_Pipe_Elbow` | pivot au milieu du bord +Y, sort au milieu du bord -X (rayon 50) |
| `SM_Pipe_Support` | plaque de 44 × 5, pieds jusqu'à -49.5 ; yaw 0 pour un tuyau selon Y, 90 selon X |

Dans la scène, les pièces sont à Z = sol + 49.5.
Les supports d'extrémité sont décalés de 2.5 vers l'intérieur.
Un support intermédiaire est posé exactement sur la jonction.

Les items voyagent à la hauteur des ports (Z = 55), donc dans la gouttière du tuyau.

## Décision

### Composants

`BP_Belt` reçoit trois `InstancedStaticMeshComponent` : `ISM_PipeStraight`, `ISM_PipeElbow` et `ISM_PipeSupport`.
Ils ont `bAbsoluteScale` à vrai, car la racine `Spline` a une échelle (1, 1, 0.25).

### Côtés de chaque case

`BuildPipeVisuals()` est appelée à la fin de `CreateBeltFromPath`.
Pour chaque case i, on note **a** le côté d'entrée et **b** le côté de sortie (0=+X, 1=+Y, 2=-X, 3=-Y).

- **Entrée** :
  - sur la première case, si un port est relié, a = côté opposé à `StartPortDir` (le côté machine) ;
  - sinon, a est le côté tourné vers la case précédente (ou vers `InputPos`).
- **Sortie** :
  - sur la dernière case, si un port est relié, b = côté opposé à `EndPortDir` ;
  - sinon, b est le côté tourné vers la case suivante (ou vers `OutputPos`).
- **Côté inconnu** (case isolée, sans port) : on prolonge en ligne droite, avec a = opposé de b. Si les deux côtés manquent : axe X.

`StartPortDir` et `EndPortDir` sont de nouvelles variables de `BP_Belt` (défaut -1).
`BPC_GridPlacer.BuildBeltFromPath` les remplit avec `BeltStartDir` et `BeltEndDir`, juste après le spawn.

### Choix de la pièce

- Si |b - a| vaut 2 : **droit**, avec r = a - 1 et le pivot sur le côté a.
- Sinon : **coude**.
  - Si b = a + 1 (mod 4) : r = a - 1, pivot sur le côté a.
  - Si a = b + 1 (mod 4) : r = b - 1, pivot sur le côté b.
- Yaw = r × 90. Le pivot est au centre de la case + 50 vers le côté choisi, à Z = sol + 49.5.

### Supports : un seul par connexion

- Chaque case pose **uniquement** le support de son côté d'entrée.
- La jonction entre deux cases appartient donc à une seule case, sans doublon.
- La dernière case pose en plus le support de son côté de sortie.
- Les deux supports d'extrémité sont décalés de 2.5 vers l'intérieur, comme dans la scène de référence.
- Yaw du support : 0 si le côté est ±Y, 90 si le côté est ±X.

### Divers

`bDebugDrawPath` passe à false par défaut. Les lignes orange restent disponibles pour le debug.

## Vérification

J'ai fait un essai dans l'éditeur sur un L de 4 cases, avec une sortie à +Y.
Résultat : 3 droits, 1 coude et 5 supports, aux positions et rotations identiques à celles de la scène de référence.

## Conséquences / limites

- Le visuel est purement cosmétique : la spline et le transport ne changent pas.
- Un belt sans port de départ a sa spline au niveau du sol (Z de la case). Ses items passent alors sous le tuyau. À corriger en ajoutant 55 au Z de secours dans `CreateBeltFromPath`.
- Deux belts distincts qui se touchent posent chacun leur support d'extrémité, décalés de 2.5. Ces supports ne se superposent pas, mais ils sont doublés. La connexion belt→belt (ADR-010) pourra supprimer celui du belt aval.
