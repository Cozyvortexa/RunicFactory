# ADR-143 — Feuillage traversable, collision des troncs et coût du tier 0

- **Statut** : implémenté ; déplacement testé en partie en PIE par script ; **récolte au bâton non validée en jeu**
- **Date** : 2026-12-17
- **Fonctionnalité** : ressources (`ADR/ressources/`)
- **Tâches roadmap** : non rattachée (demande directe)
- **Complète** : ADR-142 (gros rochers et collisions), ADR-141 (arbres récoltables)

## Contexte
Demande : 10 de chaque ressource pour la première quête ; le feuillage ne doit plus bloquer le joueur ; la hitbox des arbres doit suivre leur géométrie.

Constats :
- Buissons, fougères, feuilles, fleurs, plantes et champignons sont des `StaticMeshActor` en `BlockAll`, avec une enveloppe convexe par défaut sur le mesh : ils bloquaient le joueur. Aucun FoliageType en cause.
- Arbres : la capsule unique d'ADR-142 ne suivait pas le tronc (évasé à la base, souvent décalé ou penché). Chaque arbre n'a qu'une section et un matériau (tronc + feuilles), donc « complex as simple » avec feuilles désactivées n'était pas possible. Le tronc est en revanche l'îlot de triangles le plus bas du mesh.

## Décision
- Modifier les static meshes partagés, aucun acteur édité.
- Feuillage : aucune primitive + `Use Simple Collision As Complex` (aucune collision).
- Arbres : 3 prismes convexes par mesh, calculés à partir de la section du tronc seul (coupes à Z local 60, 135, 250 ; hauteurs 0-95, 95-190, 190-345). Parois verticales pour ne pas créer de marches. Feuilles sans collision.
- Tier 0 : valeurs de DataTable uniquement.

## Réalisation
- `DT_TierObjectives` : `T0_Stone` 95 -> 10, `T0_Plank` 60 -> 10, `T0_IronOre` 40 -> 10. Tier 1 inchangé.
- `DT_MageDialogues` : `Intro_05_PROV` et `Rappel_T0_01_PROV` disent « 10 pierres, 10 planches et 10 minerais de fer ». Recherche texte dans `Content` (hors acteurs externes) : pas d'autre occurrence des anciens montants trouvée.
- Feuillage : `Bush_1`, `Bush_2`, `Fern`, `Leaves_1`, `Flowers_1`, `Plant`, `Mushroom_1` à `Mushroom_4`.
- Troncs : `Tree_1`, `Tree_2`, `Tree_2_1`, `Tree_4`, `Pine_tree`, `Pine_tree_2`.
- Les 18 assets sont sauvegardés par chemin. Copies d'avant modification : `Saved/ADR143_avant/`.
- Rochers, cristaux, souche, personnage, Blueprints : non modifiés.
- Note technique : modifier `AggGeom` en Python ne régénère pas les convexes (GUID du BodySetup inchangé, ancien cache réutilisé). Il faut invalider le body setup (ici via `add_simple_collisions` puis retrait de la boîte).

## Vérifications (PIE, autosave arrêtée, déplacement par `AddMovementInput`)
- `Quest.GetRequired` en PIE : Stone 10, Plank 10, IronOre 10.
- Contact tronc, écart final entre la capsule du joueur et la géométrie du tronc (0 = collé à l'écorce) :
  - `Tree_1` (TreeX_198), 3 directions : 27, 27, 23 cm.
  - `Tree_2` (Tree_2_10) : 3 cm et -7 cm ; 3e direction arrêtée à 106 cm, probablement par un autre obstacle (non confirmé).
  - `Pine_tree_2` (1021) : 14 cm et -12 cm ; 3e essai non exploitable.
- Traversée : plusieurs `Bush_1`, `Bush_2`, `Fern_59` et `Flowers_1` franchis au-delà de leur centre. Un essai (`Fern_262`) n'a pas atteint le centre, cause non investiguée.
- Marche sous la couronne de `TreeX_198` : plus de 20 m parcourus sans blocage.
- Raycast Visibility (monde éditeur) vers le tronc de `TreeX_198` : touche bien cet arbre. Vers `Rock_1_502` : touche un rocher voisin (`Rock_1_478`).
- `Manuel.sav` (3329 octets) et `Autosave_0.sav` (6086 octets) : même taille et même date de modification qu'au début. Play arrêté, aucun acteur de test.

## Limites
- **Récolte non validée en jeu** : `BP_Staff.Use` appelé par script sur `TreeX_198` et `Rock_1_502` n'a donné ni bois ni pierre, y compris sur le rocher dont la collision n'a pas changé. Cause non élucidée faute de temps (dispositif de test ou régression : non tranché). Seul le raycast ci-dessus a été vérifié.
- Collision approchée : environ 25 cm d'air possible sur les gros troncs, léger enfoncement (~10 cm) par endroits ; racines non suivies finement ; rien au-dessus de 345 cm (local).
- Le feuillage n'est plus touché par aucune trace (bâton, placement de bâtiments compris).
- La modification des meshes a marqué **471 packages d'acteurs externes du niveau comme non sauvegardés** (recalcul éditeur, aucun acteur modifié volontairement). Ils n'ont pas été sauvegardés.
- Non testé : clavier/souris, `Tree_2_1`, `Tree_4`, `Pine_tree` en marche, champignons/`Plant`/`Leaves_1` en marche, affichage visuel du carnet et du suivi, dialogues en jeu, build packagé.

## Reste à faire
- Tester la récolte au clic sur un tronc et un rocher.
- Essai clavier/souris : feuillage, troncs, carnet.
- Vérifier le placement de bâtiments dans le feuillage.
