# ADR-157 — Décor du menu principal (cristaux, arbres, feuillage)

- **Statut** : Accepté (niveau non sauvegardé, en attente du Ctrl+S de l'utilisateur)
- **Date** : 2026-12-18
- **Fonctionnalité** : Menu principal (/Game/MainMenu/MainMenu)
- **Tâches roadmap** : Habillage visuel du menu principal
- **Complète** : ADR-156

## Contexte
Après ADR-156 (titre RUNIC / FACTORY en lettres géantes), le reste du paysage du menu était vide (herbe, collines sableuses).
Le joueur ne peut pas bouger : le pawn BP_MainMenuCharacter (GameMode BP_MaineMenuMode) est posé au PlayerStart (-345, 0, 92), caméra à rotation 0 (regarde +X), FOV horizontal 90 (vérifié par projection de points). Les boutons de WBP_MainMenu sont dessinés au centre de l'écran (Start, Reprendre, Charger une partie, Option, Quit).

## Décision
Ajouter des props réutilisant les assets existants (aucun import), uniquement dans le champ de la caméra, en laissant libres le titre et la zone centrale des boutons : cristaux (violet/rose, ADR-149) en grappes de tailles croissantes avec la distance, arbres (Tree_1, Tree_2, Tree_2_1, Tree_4, Pine_tree, Pine_tree_2) sur les collines latérales et en arrière-plan, feuillage (Fern, Bush_1/2, Flowers, Mushroom) au premier plan sur les côtés.

## Réalisation
- 43 acteurs StaticMesh : 16 cristaux, 10 arbres, 17 feuillages (fougères, buissons, champignons).
- Noms `MenuDeco_*`, dossier outliner `MenuDeco`, tag `MenuDeco`.
- Hauteur posée par line traces sur le Landscape (pas de flottement ni enfoncement signalé), rotations et échelles variées. Premier essai trop grand (recouvrait le titre) : supprimé et refait à plus petite échelle.
- Vérifié par capture depuis la caméra exacte du PlayerStart : titre lisible, centre/boutons dégagés, composition avant/milieu/arrière-plan. Captures : C:\dev\RunicFactory\Saved\Screenshots\cam_after2.png (finale), pie_before.png (PIE initial avec boutons).
- Le niveau n'a PAS été sauvegardé (il contient aussi le travail non sauvegardé de l'utilisateur) ; PIE arrêté.

## Limites
- Collision non désactivée explicitement sur les props (acteurs StaticMesh standard) ; sans effet pour un pawn immobile.
- Pas d'instanciation (ISM) : 43 acteurs individuels.
- Cadrage vérifié en vue éditeur (ratio ~2:1) à la caméra du pawn ; la vérification PIE après ajout n'a pas été refaite. Quelques cristaux lointains sur pente peuvent sembler légèrement en l'air.
- Peu de décor sur la colline de fond centrale (derrière RUNIC), volontairement dégagée.

## Reste à faire
- Ctrl+S sur le niveau pour conserver le décor.
- Valider visuellement en PIE ; ajuster à la main si besoin.
- Pour tout retirer : outliner, dossier `MenuDeco`, sélectionner et supprimer (ou Ctrl+Z avant sauvegarde).
- Éventuellement désactiver la collision, convertir en ISM, ajouter quelques éléments en fond.
