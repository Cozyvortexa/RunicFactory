# ADR-142 — Gros rochers récoltables, collisions des arbres et des escaliers

- **Statut** : implémenté, testé en PIE par script ; à confirmer clavier/souris en main
- **Date** : 2026-12-17
- **Fonctionnalité** : ressources (`ADR/ressources/`)
- **Tâches roadmap** : non rattachée (demande directe)
- **Complète** : ADR-141 (arbres et rochers récoltables)

## Contexte
Demande : les gros rochers doivent aussi donner de la pierre ; la hitbox des arbres et des escaliers ne suit pas la géométrie, les escaliers sont infranchissables.

Causes constatées sur les assets (`/Game/Fab/HandPaintedEnvironment/Assets/Models/`) :
- **Arbres** : les 6 meshes avaient comme collision simple **une seule enveloppe convexe** englobant tronc et feuillage, d'où des murs invisibles loin du tronc.
- **Escaliers** (`Stairs`, 8 acteurs) : également **une seule enveloppe convexe**, qui ne contient pas les marches et dont la face avant est **verticale sur environ 135 cm**. Le personnage a `MaxStepHeight` = 45 cm (angle praticable 44,8°) : il butait contre cette face.
- Profil de collision des acteurs (`BlockAll`) non en cause ; personnage non modifié.

## Décision
- Corriger les static meshes partagés, sans éditer les acteurs du niveau.
- Arbres : remplacer l'enveloppe par **une capsule autour du tronc** ; le feuillage ne bloque plus.
- Escalier : `CollisionTraceFlag = Use Complex Collision As Simple` (la collision suit les triangles du mesh).
- Gros rochers : relever le seuil existant d'ADR-141 au lieu de modifier la logique. Cristaux inchangés.

## Réalisation
- `BP_Staff` : `MaxRockWidth` 1000 -> 1 000 000, `MaxRockHeight` 400 -> 1 000 000. Compilé (0 erreur, 0 avertissement), sauvegardé.
- `Stairs` : complex as simple. Sauvegardé.
- Capsules de tronc (espace local du mesh, cm ; estimées depuis les sommets du mesh), meshes sauvegardés :

| Mesh | Centre X, Y | Rayon | Haut de la capsule (Z) |
|---|---|---|---|
| `Tree_1` | 0, 8 | 115 | 460 |
| `Tree_2` | -10, -18 | 65 | 360 |
| `Tree_2_1` | -12, -20 | 65 | 370 |
| `Tree_4` | 0, 8 | 110 | 450 |
| `Pine_tree` | 3, 5 | 48 | 230 |
| `Pine_tree_2` | -14, -14 | 50 | 260 |

- Copies des 8 assets d'avant modification : `Saved/ADR142_avant/`.
- Niveau, DataTables et personnage non modifiés.

## Vérifications
PIE sur `Lvl_FirstPerson`, autosave arrêtée. Déplacement par `AddMovementInput` (sans saut), joueur placé par script au départ de chaque essai.

**Escaliers : les 8 montés.** Z du personnage au départ -> à l'arrivée :
- `Stairs7`, `Stairs8` : -46 -> 104
- `Stairs`, `Stairs2`, `Stairs3`, `Stairs4`, `Stairs5`, `Stairs6` : -81 -> 104

**Arbres : un de chaque mesh**, marche droit vers le tronc jusqu'à l'arrêt. Distance à l'axe du tronc (attendue = rayon de capsule x scale + 34 cm de rayon du personnage) :

| Acteur | Mesh | Arrêt | Attendu |
|---|---|---|---|
| `EnvGen_Tree_4_326` | Tree_4 | 156 | 156 |
| `EnvGen_TreeX_115` | Pine_tree | 111 | 111 |
| `EnvGen_TreeX_198` | Tree_1 | 164 | 163 |
| `EnvGen_Tree_2_10` | Tree_2 | 117 | 116 |
| `EnvGen_TreeX_49` | Tree_2_1 | 95 | 95 |
| `EnvGen_Pine_tree_2_1021` | Pine_tree_2 | 102 | 102 |

**Récolte** (`BP_Staff.Use` appelé par script ~4,5 s par cible, rune Récolte forcée sur le bâton du Play, pierre et bois retirés de l'inventaire du Play avant l'essai) :
- Gros rocher `EnvGen_Rock_2_302` (~1531 x 1351 cm) : pierre 0 -> 4
- Cristal `EnvGen_Crystal_1_309` : rien
- Arbre `EnvGen_TreeX_198` avec la nouvelle collision, visé au tronc : bois 0 -> 4

Play arrêté. `Manuel.sav` (3329 octets) et `Autosave_0.sav` (6086 octets) : même taille et même date de modification qu'au début.

## Limites
- Non testé : clavier/souris réel, saut, descente des escaliers, build packagé, chargement d'une sauvegarde.
- Escaliers testés uniquement dans l'axe central, en montée.
- Arbres testés sur une direction d'approche chacun. Les capsules sont droites : sur un tronc courbé ou aux racines, l'écart avec le visuel peut rester visible.
- Le feuillage n'a plus de collision simple : viser les feuilles ne récolte plus forcément l'arbre (il faut viser le tronc), et un bâtiment peut probablement être posé sous ou dans le feuillage (placement non testé).
- Le seuil « gros rocher » est neutralisé : tout `Rock_*` est récoltable, y compris les grands rochers de bordure (`EnvGen_BoundRock_*`).
- Au début de la session, l'acteur `DirectionalLight` du niveau était déjà marqué non sauvegardé. Il n'a été ni modifié volontairement ni sauvegardé par cette tâche.

## Reste à faire
- Essai en jeu clavier/souris : escaliers, arbres, gros rocher.
- Vérifier le placement de bâtiments près des arbres.
