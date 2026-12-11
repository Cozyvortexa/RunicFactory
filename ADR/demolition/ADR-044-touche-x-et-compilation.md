# ADR-044 — La touche X démolit à tout moment, et BPC_GridPlacer compile

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : démolition (`ADR/demolition/`)
- **Tâches roadmap** : M08
- **Corrige** : ADR-042

## Contexte

L'ADR-042 a remplacé la touche F par X pour l'action `IA_RemoveBuilding` dans `IMC_Default`. Après test, le développeur rapporte deux problèmes :

1. « La touche X ne fait rien du tout. Il faut entrer dans un mode spécifique pour détruire l'objet ? »
2. « RefundBuilding est utilisé dans RemoveTargeted, sa suppression empêche la compilation. » On lui avait conseillé de supprimer à la main un Return Node orphelin dans `RefundBuilding`.

## Cause

**Touche X : le mapping n'était pas en cause.** Vérifications faites dans l'éditeur :

- `IMC_Default` contient bien `X → /Game/Input/Actions/IA_RemoveBuilding`, sans trigger ni modifier. L'asset est identique à sa version sauvegardée (pas de modification en attente). Aucune autre touche n'est liée à `IA_RemoveBuilding`.
- `IA_RemoveBuilding` est de type Boolean, avec Consume Input activé.
- `BP_FirstPersonPlayerController` ajoute `IMC_Default` et `IMC_MouseLook`. Ce sont les deux seuls contextes du projet, et `IMC_MouseLook` ne mappe que `Mouse2D`. Aucun autre contexte ne consomme donc X.
- `BPC_GridPlacer.RemoveTargeted` ne teste aucun mode. Il fait EnsureGrid, vérifie que la grille est valide, puis lance un line trace caméra (repli sur `GetCursorGridPoint`) et appelle `GetActorAtCell`, `RefundBuilding` puis `RemoveActor`.
- **La vraie cause est dans `BP_FirstPersonCharacter`.** Le chemin est `EnhancedInputAction IA_RemoveBuilding (Started)` → `Branch(GridPlacer.bIsPlacing)`. Seule la sortie **else** était reliée à `GridPlacer.RemoveTargeted`, et la sortie **then** n'était reliée à rien. X ne démolissait donc que **hors** mode pose. Or `bIsPlacing` passe à vrai dès qu'un objet de construction est en main : le graphe fait `Set ObjectInHand` → `StartPlacement`. Avec un bâtiment sélectionné dans la barre d'accès rapide, X était ignoré sans aucun retour. Pour le joueur, la touche « ne faisait rien ».

**Compilation de BPC_GridPlacer : rien n'est cassé dans l'état actuel.** `BPC_GridPlacer` compile sans erreur ni avertissement (0/0). La fonction `RefundBuilding(Target: Actor) → bRefunded: bool` existe toujours. `RemoveTargeted` l'appelle deux fois : une fois sur le chemin du line trace et une fois sur le chemin de repli `GetCursorGridPoint`. Chaque appel se fait juste avant le `RemoveActor` correspondant, avec la bonne cible (`FoundActor`). `RefundBuilding` contient trois Return Nodes :
- `bRefunded = true` est relié à la fin du chemin principal (après l'inventaire du bâtiment) ;
- `bRefunded = false` est relié au `Completed` de la boucle sur `DT_Items` (aucun objet trouvé) ;
- le troisième, le nœud d'origine, est **orphelin** : aucun fil d'exécution ne l'atteint.

Un Return Node orphelin ne change rien à la compilation ni à l'exécution. L'erreur vue par le développeur venait sans doute d'une suppression faite par erreur sur un nœud utilisé (l'appel `RefundBuilding` dans `RemoveTargeted`, ou la fonction elle-même). Cette suppression n'a pas été sauvegardée : les graphes chargés sont identiques au fichier sauvegardé.

## Décision

- X doit démolir le bâtiment visé **à tout moment**, sans mode spécial, comme F le faisait. La condition `bIsPlacing` n'avait pas de raison fonctionnelle documentée. Elle peut être levée sans risque : `RemoveTargeted` ignore le propriétaire dans son trace, cherche le bâtiment via le registre de la grille (`GetActorAtCell`), où le fantôme de pose n'est pas inscrit, et le fantôme se remet à jour au tick suivant (`UpdateGhost`).
- La logique de mode reste dans `RemoveTargeted` sous la forme d'un Branch. Les deux sorties mènent à la démolition, ce qui garde un point d'accroche si l'on veut plus tard un comportement différent en mode pose.
- Dans `RefundBuilding`, on laisse en place le Return Node orphelin : il ne gêne pas, et le supprimer à la main expose à une erreur de manipulation. Il ne faut pas supprimer `RefundBuilding` ni ses appels.

## Réalisation

- `BP_FirstPersonCharacter` (EventGraph) : la sortie `then` du Branch `bIsPlacing` (nœud `30CD9A98…`) est maintenant reliée à `GridPlacer.RemoveTargeted` (`F98B0BB6…`). La sortie `else` l'était déjà. Un commentaire ADR-044 a été ajouté sur le Branch. Le Blueprint a été compilé (0 erreur, 0 avertissement) puis sauvegardé.
- `BPC_GridPlacer` : aucune modification de graphe. Il a été recompilé (0 erreur, 0 avertissement) et sauvegardé. La sauvegarde n'a écrit qu'un changement d'ordre des catégories dans l'éditeur.
- `IMC_Default` et `IA_RemoveBuilding` : non modifiés. Ils sont corrects et déjà sauvegardés.
- Test à faire en jeu : viser un bâtiment posé et appuyer sur X, une fois les mains vides et une fois avec un bâtiment en main (mode pose). Dans les deux cas, le bâtiment doit disparaître et son remboursement être donné ou lâché au sol.
