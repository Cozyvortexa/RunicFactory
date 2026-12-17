# ADR-124 — La fenêtre du générateur de fortune affiche la machine liée

- Statut : Acceptée (vérifiée en Play avec captures d'écran, touche E et glisser-déposer à la souris à confirmer)
- Date : 2026-12-16
- Fonctionnalité : générateur de fortune (`ADR/generateur-de-fortune/`)
- Tâches roadmap : M16
- Complète : ADR-109, ADR-117, ADR-122

## Contexte
ADR-122 affiche la machine liée dans le texte 3D au-dessus du générateur. L'interface ouverte avec E (ADR-109, `WBP_StorageWidget`, partagée avec le coffre) ne la montrait pas. Décision du développeur : le générateur reste lié à une seule machine, et sa fenêtre doit indiquer laquelle.

## Décision
Une ligne de texte sous le titre de la fenêtre, visible seulement quand l'inventaire ouvert appartient à un `BP_FortuneGenerator`. Aucun changement au choix de la cible, à la combustion ni au texte 3D.

| Cas | Ligne affichée |
|---|---|
| Machine liée | `Alimente : Fonderie (4 m)` |
| Pas de machine liée (avec ou sans bois) | `Aucune machine à portée` |
| Coffre | aucune ligne (`Collapsed`) |

## Réalisation
- Seul asset modifié : `/Game/Widgets/WBP_StorageWidget`. Aucun C++. `BP_FortuneGenerator` n'est pas modifié.
- Nouveau `TextBlock` `LinkLineText` dans `Content`, juste après `StorageTitle`, `Collapsed` par défaut.
- `Event Tick` du widget (inutilisé jusque-là) : si `StorageInventory` est valide et que son propriétaire est un `BP_FortuneGenerator`, appel de `GetLinkLine` (ADR-122, avec `MachineNames`), retrait du `<br>`, puis `Set Text` et visibilité `HitTestInvisible`. Sinon `Collapsed`.
- `GetLinkLine` renvoie une chaîne vide quand la ligne d'état du texte 3D dit déjà « Aucune machine à portée » ; le widget affiche alors « Aucune machine à portée ».
- Widget compilé sans erreur ni avertissement et sauvegardé. Niveau non modifié.

## Vérifications faites
En Play, avec un générateur, un coffre et une fonderie temporaires (disparus à l'arrêt du Play). Fenêtres ouvertes en appelant par Python `DisplayWidget`, le message envoyé par la touche E. Contrôle par captures de la fenêtre de l'éditeur (non conservées) et par lecture du `TextBlock`.

| Situation | Observé |
|---|---|
| Générateur à sec, aucune machine | « Aucune machine à portée » à l'écran |
| Fenêtre laissée ouverte, fonderie posée à 4 m | la ligne passe à « Alimente : Fonderie (4 m) » sans rouvrir ; visibilité lue : `HitTestInvisible` |
| Fenêtre du coffre | aucune ligne à l'écran ; `LinkLineText` lu `Collapsed`, texte vide |
| Fonderie détruite, générateur rouvert, puis 5 bois mis par `LoadInventoryFromText` | « Aucune machine à portée » à l'écran (cas où `GetLinkLine` renvoie une chaîne vide) |

Autosave arrêtée au début du Play ; `Manuel.sav` et `Autosave_0.sav` ont la même taille et la même date avant et après.

## Limites
- Non testé avec un vrai appui sur E ni avec un vrai glisser-déposer à la souris. Que la ligne n'intercepte pas le dépôt repose sur sa visibilité `HitTestInvisible` (lue en Play), pas sur un essai de dépôt.
- La disparition de la machine pendant que la même fenêtre reste ouverte n'a pas été observée isolément (la fenêtre a été rouverte au moment de la destruction). Le code est le même à chaque Tick.
- Vérifié à une seule résolution, avec « Fonderie » uniquement. Les autres noms viennent de `MachineNames` (ADR-122).
- La ligne est recalculée à chaque frame tant que la fenêtre est ouverte.
- Le titre de la fenêtre du générateur reste « Coffre » (limite déjà notée dans ADR-109).

## Reste à faire
- Confirmer en jeu : E sur le générateur, lire la ligne, glisser du bois dans l'emplacement, puis ouvrir un coffre.
- Éventuellement, titre propre au générateur.
