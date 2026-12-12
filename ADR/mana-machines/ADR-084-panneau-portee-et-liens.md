# ADR-084 — Panneau du pylône : affichage des portées et choix des liens

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-11
- **Fonctionnalité** : réseau de mana (`ADR/mana-machines/`)
- **Tâches roadmap** : M17
- **Complète** : ADR-079, ADR-082

## Contexte
Retour du développeur après le premier test : « il est impossible de savoir la portée de chaque pylône » et « il est impossible de choisir quel pylône est relié à quel pylône ». ADR-082 a ajouté en C++ `SetRangeVisible`, `AreRangesVisible`, `GetCandidatePylons`, `IsLinkBlocked`, `SetLinkBlocked`, `IsLinkedTo`. Il manquait l'interface dans `WBP_ManaPylon` (ADR-079).

## Décision
- Le panneau du pylône reçoit une case « Afficher la portée », un rappel des portées et des compteurs, et une liste scrollable des pylônes à portée avec un bouton Lier / Délier par ligne.
- Les lignes sont des widgets dédiés `WBP_ManaPylonLinkRow`, créés à l'exécution (Create Widget) et ajoutés dans une ScrollBox ; on évite ainsi la limite des NamedSlot hérités (contournement ADR-069).
- La ligne est autonome : elle porte le pylône courant, l'autre pylône et son rang, et se rafraîchit seule. Aucune référence vers `WBP_ManaPylon` (pas de dépendance circulaire).
- Les portées sont masquées à la fermeture du panneau (`Event Destruct`).
- Un second timer de 0,2 s (`RefreshExtras`) est ajouté, séparé de `RefreshStats` (ADR-079) pour ne pas modifier la logique existante (bouton « Relancer le réseau », fermeture inchangés).

## Réalisation
Assets : `/Game/Widgets/Mana/WBP_ManaPylon` (modifié) et `/Game/Widgets/Mana/WBP_ManaPylonLinkRow` (nouveau). Compilés sans erreur ni avertissement et sauvegardés. `BP_FirstPersonCharacter` non touché.

**WBP_ManaPylon**
- Nouveau bloc `ExtraBox` inséré dans `VBox` entre `CountsText` et `ResetButton` : `ShowRangeCheck` + `ShowRangeLabel`, `RangeInfoText`, `ConnectionsText`, `MachinesText`, `LinksHeader`, `LinksSize` (SizeBox, hauteur 200) contenant `LinksScroll` (ScrollBox). Taille du `Panel` portée de 520x420 à 520x700.
- `InitExtras` (appelée après le `K2_SetTimer` de `SetupPylon`) : `IsValid(PylonRef)` ; `ShowRangeCheck.SetIsChecked(AreRangesVisible())` ; `RangeInfoText` = « Liaison : LinkRange/100 m — Machines : MachineRange/100 m » (15 m et 10 m par défaut) ; `BuildLinkList` ; timer 0,2 s en boucle sur `RefreshExtras` ; premier appel de `RefreshExtras`.
- `BuildLinkList` : `IsValid(PylonRef)`, `ClearChildren(LinksScroll)`, `GetCandidatePylons`, puis pour chaque pylône valide (`IsValid`) : Create Widget `WBP_ManaPylonLinkRow` → `SetupRow(PylonRef, autre, index)` → `LinksScroll.AddChild`.
- `RefreshExtras` (timer) : `IsValid(PylonRef)` ; « Connexions : n / MaxPylonLinks » (n = longueur de `GetLinkedPylons`) ; « Machines : m / MaxMachines » (m = longueur de `GetConnectedMachines`) ; boucle sur les enfants de `LinksScroll`, Cast vers `WBP_ManaPylonLinkRow` puis `RefreshRow`. Aucune reconstruction de liste dans le timer.
- `ShowRangeCheck.OnCheckStateChanged(bIsChecked)` : `IsValid(PylonRef)` puis `SetRangeVisible(bIsChecked)`.
- `Event Destruct` : après `K2_ClearTimer("RefreshStats")`, `K2_ClearTimer("RefreshExtras")` puis `IsValid(PylonRef)` → `SetRangeVisible(false)`.

**WBP_ManaPylonLinkRow** (HorizontalBox : `LabelText`, `StateText`, `ToggleButton` + `ToggleLabel`)
- Variables : `OwnerPylon`, `OtherPylon` (ManaPylon), `RowIndex`.
- `PairValid` (pure) : `IsValid(OwnerPylon)` ET `IsValid(OtherPylon)`.
- `SetupRow(Pylon, Other, Idx)` : pose les variables, si valide écrit « Pylône #k — 12,3 m » (distance `GetDistanceTo`/100, 1 décimale, k = index dans la liste, à partir de 0), puis `RefreshRow`.
- `RefreshRow` : si valide, `StateText` = « Relié » (vert) si `IsLinkedTo`, sinon « Non relié » (gris) ; `ToggleLabel` = « Lier » si `IsLinkBlocked`, sinon « Délier ».
- `ToggleButton.OnClicked` : si valide, `SetLinkBlocked(Autre, NOT IsLinkBlocked(Autre))` puis `RefreshRow`.

## Reste à faire
- **Test en jeu** : poser 3 pylônes à moins de 15 m, ouvrir le panneau (E) ; cocher « Afficher la portée » (disques visibles, décochés à la fermeture) ; vérifier les compteurs ; cliquer « Délier » sur une ligne et constater que l'arc disparaît et que la ligne passe à « Non relié / Lier » ; refermer et vérifier que les disques disparaissent.
- Écart avec la demande : la liste n'est pas reconstruite à chaque clic. Sa composition ne dépend que de la portée (qui ne change pas au clic) ; la ligne cliquée se rafraîchit aussitôt et les autres lignes au tick suivant (0,2 s). Si la liste doit changer avec le déplacement des pylônes, rappeler `BuildLinkList`.
- Si un pylône candidat devient invalide pendant l'ouverture, sa ligne est conservée mais ne se met plus à jour jusqu'à la réouverture.
- Une ligne « Non relié » peut aussi signifier « connexions pleines » (non distingué du lien interdit, comme demandé) ; le bouton propose alors « Délier ».
- Le survol d'une ligne (mise en évidence du pylône) n'est pas fait (facultatif).
- Textes en dur (pas de localisation) ; les distances s'affichent selon le séparateur décimal de la locale.
- Le format du gris/vert des états (`SlateColor` en défaut de broche) n'a pas été contrôlé visuellement en jeu.
- Une copie stray de `WBP_ManaPylonLinkRow` créée par erreur dans `/Game/UI` a été supprimée.
