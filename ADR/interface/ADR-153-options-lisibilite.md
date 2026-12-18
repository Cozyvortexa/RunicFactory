# ADR-153 — Options : lisibilité (fond opaque, texte noir, tableau des touches, FPS « Illimité »)

- **Statut** : implémenté et compilé ; vérifié en PIE depuis le menu principal uniquement (voir Limites)
- **Date** : 2026-12-18
- **Fonctionnalité** : menu d'options (`ADR/interface/`)
- **Tâches roadmap** : M28 à M31
- **Complète** : ADR-151, ADR-152

## Contexte
Ouvert depuis la pause, `WBP_Options` se superposait au menu pause (boutons, titre, « Comment jouer », « Me débloquer ») : textes illisibles. Texte blanc sur boutons gris clair, onglet actif lavande sur gris, touches en simples lignes de texte, FPS 0 affiché « 0 », FPS toujours à 60 à l'ouverture, bouton Exit hors de la fenêtre (positions fixes, sans texte).

## Décision
Changements limités à `WBP_Options` (`WBP_PauseMenu` et `WBP_MainMenu` non modifiés).
- Recouvrement : `Border_0` est étiré sur tout l'écran (ancres 0,0-1,1) et opaque (fond sombre). Les menus restent en dessous mais ne sont plus visibles ni cliquables ; on ne les masque donc pas un par un, la restauration à la sortie est celle de `Remove from Parent` déjà en place.
- Panneau clair `OptPanel` (800x560, centré, ancres centre) derrière `OptionsRoot` (740x470).
- Textes Affichage, onglets, boutons preset et explication en noir. Onglet actif : fond violet #8B62F5 (boutons `SetBackgroundColor` ajoutés aux clics d'onglet), inactif gris clair. Libellés accentués (Luminosité, Ratio de l'écran, Fenêtre, Plein écran fenêtré).
- Touches : `TouchesScroll` (ScrollBox, remplit la page) contenant un tableau Action | Touche : en-tête violet, lignes alternées, colonne touche en violet foncé gras. `TouchesTable` (TextBlock existant, reparenté) est la cellule « Déplacement » : « Z Q S D / flèches » ou « W A S D / flèches » selon le preset. Lignes : Déplacement, Regarder, Courir, Sauter, Interagir, Inventaire, Construire, Démolir, Carnet (J), Menu pause (F1), Annuler la pose (Échap), Emplacements de sauvegarde (F10), Runes (chiffres 1 à 9 / molette). Pause : F1 seulement (ADR-152 : Échap = annuler la pose, arrête le Play dans l'éditeur). P (stats) non listé : existence non vérifiée.
- FPS : au `PreConstruct`, lecture de `GetFrameRateLimit`, calcul de `FpsIdx` (0=30, 1=60, 2=120, 3=144, 4=240, 5=illimité) et du texte ; 0 affiche « Illimité » à l'ouverture et après clic sur le bouton.
- Exit : `Exitbutton` ancré au centre, aligné (1,0), en haut à droite du panneau, z-order 10, avec texte « Fermer ». Aucun décalage hors canvas.

## Réalisation
Vérifié en PIE (clics `widget_click`, captures lues) depuis le menu principal : Option ouvre une fenêtre qui masque entièrement le menu ; page Affichage en texte noir ; Touches : tableau lisible, en-tête, lignes alternées, défilement dans la fenêtre, onglet actif violet ; Fermer cliqué : le menu principal revient complet. Compilation sans erreur ni avertissement, assets sauvegardés. Le preset n'a pas été changé (AZERTY), luminosité et FPS non modifiés.

## Limites
- NON vérifié : ouverture depuis le menu pause (F1) en jeu et Reprendre après Exit. Le fond plein écran devrait couvrir la pause (même mécanisme), mais non testé ; mode d'entrée / curseur au retour non revérifiés pour la pause.
- NON vérifié : 1280x720 en jeu (seulement l'aperçu du Widget Blueprint ; ancres centrées, panneau de taille fixe 800x560 : tient à 720p avec mise à l'échelle DPI).
- « Illimité » : lu à l'ouverture en preview/PIE (valeur 120 lue, pas 0) ; le chemin limite = 0 n'a pas été exécuté en jeu. Clic sur le bouton FPS non testé après modification.
- Luminosité : le curseur était au milieu (valeur 1,0) à l'ouverture, cohérent avec la valeur sauvegardée ; texte de valeur affiché « 1 » ; non testé avec une valeur différente.
- Contraste : le texte « Fermer » est noir sur rose, lisible mais terne ; les boutons de la page Affichage restent gris moyen. Les boutons preset gardent leurs couleurs vert/gris foncé (texte noir sur gris foncé du preset inactif : contraste moyen).
- Le décalage vertical entre ScrollBox et page Affichage n'a pas été affiné ; la liste « Comment jouer » du menu pause (ADR-152) n'est toujours pas liée au preset.

## Reste à faire
1. Tester en PIE : ouverture depuis F1, Exit, Reprendre, curseur et mode d'entrée.
2. Tester FPS illimité (0) et cycle du bouton, luminosité sauvegardée différente de 1.
3. Contrôler 1280x720 en jeu ; éclaircir le gris des boutons inactifs.
4. Supprimer `KeyPresetW` ; lier « Comment jouer » au preset.
