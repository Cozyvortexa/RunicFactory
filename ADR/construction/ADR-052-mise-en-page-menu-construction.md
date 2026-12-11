# ADR-052 — Mise en page du menu de construction (entrées empilées)

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : construction (`ADR/construction/`)
- **Tâches roadmap** : M07
- **Corrige** : ADR-047

## Contexte
Le menu de construction (touche B, ADR-047) affiche bien le titre « Construction (B) », mais toutes les entrées
`WBP_BuildMenuEntry` (une par ligne de `DT_Items` ayant un `BuildingActorClass`) sont dessinées au même endroit,
en haut au centre du cadre : les textes se superposent (« FMaaSalogal00 ») et on ne peut pas cliquer sur le bon
bâtiment. Construire est donc impossible. Le développeur veut aussi voir clairement la quantité disponible
(« × N ») de chaque bâtiment dans l'inventaire.

## Cause
- `WBP_BuildMenu` était correct : `RootCanvas > Frame (Border 480×560, centré) > Root (VerticalBox) > [Title, EntryList (VerticalBox)]`,
  et le graphe (Event Construct → Get Data Table Row Names → For Each → Get Data Table Row DT_Items → Branch
  « Is Valid Soft Class » → Create Widget WBP_BuildMenuEntry (ItemData) → **EntryList.AddChild**) ajoute bien les entrées
  dans une VerticalBox.
- Le défaut était dans `WBP_BuildMenuEntry` : sa racine était un **CanvasPanel** contenant `EntryButton` ancré en
  « stretch » plein (anchors 0,0 → 1,1, offsets 0). Un CanvasPanel ne calcule sa taille désirée qu'à partir des
  enfants non étirés ; ici la taille désirée de chaque entrée était donc **0 × 0**. La VerticalBox empilait des lignes
  de hauteur 0 au même Y, et le contenu (qui déborde sans clipping) se superposait.

## Décision
- Garder la structure existante (pas de recréation des widgets, pour conserver les variables `EntryButton`, `Icon`,
  `NameText`, `CountText` utilisées par les graphes et l'événement lié `On Clicked (EntryButton)`).
- Donner une taille désirée réelle à chaque entrée en insérant une **SizeBox** ancrée en haut à gauche dans le
  CanvasPanel racine, et y placer le Button.
- Envelopper la liste dans une **ScrollBox** pour supporter plus d'entrées que la hauteur du cadre.
- Afficher la quantité au format « × N ».

## Réalisation
`/Game/Widgets/Build/WBP_BuildMenuEntry`
- Ajout de `EntrySize` (SizeBox, MinDesiredHeight 56, MinDesiredWidth 420) sous `RootCanvas`, slot Canvas ancré
  (0,0), position 0, taille 440 × 60 → la taille désirée de l'entrée vaut 440 × 60.
- `EntryButton` déplacé dans `EntrySize` (alignement Fill/Fill). Arbre final :
  `RootCanvas > EntrySize > EntryButton > Row (HorizontalBox) > [Icon, NameText (Fill), CountText]`.
- `Icon` : Brush.ImageSize = 48 × 48.
- `CountText` : padding gauche 12 / droite 8, texte par défaut « × 0 ».
- Logique de clic inchangée : `On Clicked (EntryButton)` → CloseBuildMenu → GridPlacer.CancelPlacement →
  StartPlacement(classe chargée depuis ItemData).

`/Game/Widgets/Build/WBP_BuildMenu`
- Ajout de `EntryScroll` (ScrollBox verticale, barre Auto) dans `Root`, slot Fill ; `EntryList` déplacée dedans.
  Arbre final : `RootCanvas > Frame > Root > [Title, EntryScroll > EntryList]`.
- Graphe : le texte de quantité passe de `To Text (Integer)` à
  `GetOwnedItemCount.Count → To String (Integer) → Concat("× ", …) → To Text (String) → CountText.SetText`.
  (L'ancien nœud `To Text (Integer)` reste dans le graphe, débranché, sans effet.)
- Désactivation si N = 0 : déjà présente (`Set Is Enabled(entry, Count > 0)` sur le widget d'entrée) ; la
  désactivation d'un UserWidget se propage à ses enfants, donc au Button (non cliquable, rendu grisé).

Les deux Widget Blueprints compilent sans erreur ni avertissement et sont sauvegardés.

Reste à faire / à vérifier en jeu :
- Tester en PIE : lignes distinctes, clic → placement du bon bâtiment, entrées à 0 grisées.
- La quantité n'est calculée qu'à la construction du menu ; si le menu est réutilisé sans être recréé, « × N » ne se
  met pas à jour.
- La largeur de ligne est fixe (440) ; à ajuster si le cadre (480) change.
