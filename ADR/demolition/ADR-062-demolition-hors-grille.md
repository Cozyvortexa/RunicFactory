# ADR-062 — Démolition des bâtiments posés hors grille

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : démolition (`ADR/demolition/`)
- **Tâches roadmap** : M08
- **Complète** : ADR-044, ADR-051

## Contexte

Retour du développeur : un extracteur posé à la main dans le niveau de base (sans passer par la grille de construction) ne peut pas être détruit avec la touche X (`IA_RemoveBuilding` → `BPC_GridPlacer.RemoveTargeted`).

`RemoveTargeted` lance un line trace depuis la caméra (portée `PlaceRange`, 3000), puis :
1. **chemin « trace direct »** : si l'acteur touché implémente `BPI_GridPlaceable`, il cherche la cellule sous le point d'impact (`WorldToCell` → `GetActorAtCell`), puis `RefundBuilding` → `BP_BuildGrid.RemoveActor` ;
2. **repli « par la grille »** : sinon, `GetCursorGridPoint` → `GetActorAtCell`, puis `RefundBuilding` → `RemoveActor`.

## Cause

`BP_BuildGrid.RemoveActor` n'est pas en cause : il fait `IsValid` → `UnregisterActor` → `OnRemoved` → `DestroyActor` et détruirait n'importe quel acteur valide. Le problème est en amont : **les deux chemins ne vont jusqu'à `RemoveActor` que si `GetActorAtCell` trouve l'acteur dans la grille**. Un acteur placé à la main n'est enregistré dans aucune cellule, donc `bFound` est faux sur les deux chemins et la fonction renvoie `bRemoved = false` sans rien faire. Et s'il n'y a pas du tout de `BP_BuildGrid` dans le niveau, la fonction sortait avant même le trace (`Grid` invalide → retour faux).

## Décision

Ajouter un dernier recours « hors grille » à la fin de la démolition : si la grille ne connaît pas l'acteur touché par le trace (ou s'il n'y a pas de grille), et que cet acteur **est un bâtiment**, on le rembourse une fois puis on le détruit.

Un acteur est considéré comme un bâtiment si :
- `RefundBuilding(Target)` renvoie `bRefunded = true`. Ce booléen n'est vrai que s'il existe une ligne `DT_Items` dont `BuildingActorClass` est la classe de l'acteur, ce qui revient à la même recherche. Pour un acteur qui n'est pas un bâtiment, `RefundBuilding` ne fait rien et renvoie faux (le vidage de convoyeur ne s'applique qu'à `ABeltConveyor`) ;
- **ou** sa classe hérite de `BP_BaseFactory`, `ABeltConveyor` (`/Script/RunicFactory.ABeltConveyor`), `BP_BasicStorage` ou `BP_FortuneGenerator`.

Tout autre acteur (sol, paysage, `BP_MinableArea`, personnage) n'est jamais détruit. Le personnage est de toute façon ignoré par le trace.

**Un seul remboursement par démolition** : le chemin hors grille n'est atteint que par les sorties « non trouvé » des chemins grille, qui n'appellent jamais `RefundBuilding`. Il appelle lui-même `RefundBuilding` une seule fois.

## Réalisation

Seul `/Game/Blueprint/Grid/BPC_GridPlacer` a été modifié. `BP_BuildGrid` a seulement été lu.

- **Nouvelle fonction privée `RemoveOffGridBuilding(Target: Actor) → bRemoved: bool`** :
  `IsValid(Target)` → `RefundBuilding(Target)` → condition bâtiment (`bRefunded` OU 4 × `ClassIsChildOf(GetObjectClass(Target), …)`) → si `Grid` est valide : `Grid.RemoveActor(Target)`, pour garder `UnregisterActor` et le message `OnRemoved`. Ensuite, si `IsValid(Target)` est encore vrai (pas de grille, ou acteur pas détruit) : `DestroyActor(Target)`. Elle renvoie vrai. Si l'acteur n'est pas valide ou pas un bâtiment, elle renvoie faux sans rien détruire.
- **Recâblage de `RemoveTargeted`** :
  - le line trace s'exécute maintenant **avant** le test `IsValid(Grid)` (`EnsureGrid` → trace → branche grille) ;
  - `Grid` invalide → `RemoveOffGridBuilding(HitActor)` ;
  - repli grille : cellule vide (`GetActorAtCell.bFound` faux) → `RemoveOffGridBuilding(HitActor)` ;
  - repli grille : pas de point sous le curseur (`GetCursorGridPoint.bHit` faux) → `RemoveOffGridBuilding(HitActor)` ;
  - la sortie de `RemoveOffGridBuilding` alimente le `bRemoved` du nœud de retour. Si le trace n'a rien touché, `HitActor` est nul et la fonction renvoie faux.
- Deux nœuds Return de `RemoveTargeted` (`bRemoved = false`) ne sont plus reliés. L'outil ne peut pas supprimer les nœuds de résultat, mais ils sont sans effet.
- Le Blueprint compile (UpToDate, 0 erreur, 0 avertissement) et il est sauvegardé.

**Limites connues** :
- Si le trace touche un bâtiment hors grille qui implémente `BPI_GridPlaceable` et que la cellule visée par le curseur contient **un autre** bâtiment enregistré, le repli grille démolit ce dernier en premier. Ce comportement existait déjà avant ce correctif.
- Non testé en jeu : il reste à vérifier avec X sur l'extracteur posé dans le niveau de base (remboursement de la ligne `DT_Items` et de l'inventaire interne, puis disparition de l'acteur).
