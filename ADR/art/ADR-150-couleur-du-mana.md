# ADR-150 — Couleur de base du mana (barre de mana = violet des cristaux)

- **Statut** : Accepté (vérification en Play partielle, voir Limites)
- **Date** : 2026-12-18
- **Fonctionnalité** : Direction artistique / HUD, barre de mana du joueur
- **Tâches roadmap** : Barre de mana aux couleurs des cristaux ; documenter la couleur de base du mana
- **Complète** : ADR-149 (couleur des cristaux), ADR-017 / ADR-018 (barre de mana)

## Contexte

La barre de mana (`WBP_ManaBar`, ProgressBar créée par `BPC_Mana`) était bleue. Le développeur veut qu'elle reprenne la couleur de base des cristaux et que cette couleur soit enregistrée quelque part comme « couleur de base du mana ». Valeur lue en direct dans le matériau `Crystals` : `CrystalBaseColor` = linéaire (0.257, 0.121, 0.913, 1), environ #8B62F5 (conforme à ADR-149).

## Décision

- Une DataTable `DT_Palette` devient la source de vérité en jeu, ligne `ManaBase`.
- `WBP_ManaBar` lit cette ligne au Construct et l'applique au remplissage ; si la ligne manque, repli sur la même valeur codée en dur.
- Un document `ADR/art/Charte-graphique.md` décrit la palette et la règle « tout ce qui est lié au mana part de cette couleur ».

## Réalisation

- Créés : `/Game/Data/S_PaletteRow` (struct : `Color` LinearColor, `Usage` String), `/Game/Data/DT_Palette` avec la ligne `ManaBase` (relue par inspect : couleur et texte d'usage corrects). Sauvegardés.
- Modifié : `/Game/Widgets/WBP_ManaBar`, EventGraph, après Event Construct : `Get Data Table Row (DT_Palette, ManaBase)` ; sortie Found : Break `S_PaletteRow`, `Color` vers `ManaProgressBar.SetFillColorAndOpacity` ; sortie RowNotFound : même fonction avec (0.257, 0.121, 0.913, 1) codé en dur. Aucune variable ni paramètre de fonction ajouté. Compilé sans erreur et sauvegardé.
- Créé : `ADR/art/Charte-graphique.md`.
- Non modifiés : fond / contour de la barre, `BPC_Mana`, la fonction `Get_ManaProgressBar_Percent`, le matériau, les autres widgets.

## Limites

- Vérifié en Play : capture de l'éditeur avec HUD, la barre en bas à gauche est pleine et violette (rendu visuellement proche du violet des cristaux visibles dans la scène ; couleur à l'écran comparée à l'oeil, pas mesurée au pixel). Le chemin « ligne trouvée » ou « repli » exécuté n'est pas distingué (pas de log ajouté).
- NON testé : barre vide (lisibilité du fond), mise à jour de la barre quand le mana change, branche de repli (ligne absente).
- La couleur de conception du ProgressBar dans le designer n'a pas été changée (l'aperçu du designer peut rester bleu ; seul le Construct applique la couleur). Je n'ai pas trouvé d'outil fiable pour le style du ProgressBar.
- `CrystalBaseColor` du matériau et `DT_Palette/ManaBase` sont deux copies à synchroniser à la main.
- Aucun pointeur ajouté dans un GDD : le GDD (Claude Docs) est resté intact, le README ne parle pas de graphisme.

## Reste à faire

- Tester barre vide et variation du mana en jeu ; ajuster le fond si peu lisible.
- Définir la couleur du ProgressBar dans le designer (aperçu) à la même valeur.
- Migrer les autres visuels de mana listés dans le TODO de la charte (jauges de machines, pylônes, extracteur, textes, minimap).
- Ajouter une ligne pour l'accent de lueur si besoin.
