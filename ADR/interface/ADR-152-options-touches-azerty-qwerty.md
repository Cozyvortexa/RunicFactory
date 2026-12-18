# ADR-152 — Options : onglet Touches (preset clavier AZERTY / QWERTY)

- **Statut** : implémenté, compilé ; déplacement vérifié en jeu (voir Vérification)
- **Date** : 2026-12-18
- **Fonctionnalité** : menu d'options (`ADR/interface/`)
- **Tâches roadmap** : M31
- **Complète** : ADR-071, ADR-031, ADR-151

## Contexte
`IMC_Default` (`/Game/Input/`) mappe aujourd'hui Z/Q/S/D (pas de W/A au moment de l'inspection, malgré ADR-031), les flèches, et les runes 1-9 à la fois sur les caractères AZERTY (& é " ' ( - è _ ç) et sur One..Nine. Il est ajouté par `BP_FirstPersonPlayerController` (BeginPlay). Pas d'édition C++ (compilation possible en cours).

## Décision
Ne pas modifier `IMC_Default`. Deux contextes de surcharge, ajoutés au runtime avec priorité 10 sur le sous-système Enhanced Input du joueur local :
- `IMC_KeysQwerty` : W (IA_Move, Swizzle) et A (IA_Move, Negate) ajoutés ; Z, Q et les 9 caractères du haut de rangée AZERTY mappés sur `IA_KeyBlock` (action vide, consomme l'entrée) pour masquer les mappings d'`IMC_Default`. One..Nine restent actifs (déjà dans `IMC_Default`). S, D, flèches, E, I, B, X, J, Maj, Espace, souris inchangés.
- `IMC_KeysAzerty` : bloque One..Nine et W via `IA_KeyBlock`. Z/Q/S/D et les caractères AZERTY viennent d'`IMC_Default`.
- Preset = entier `KeyPreset` (0 = AZERTY, défaut ; 1 = QWERTY), dans `BP_RunicOptionsSave` (slot `RunicOptions`) et dans `BP_RunicGameInstance` (chargé dans Event Init, avant le réglage de luminosité).
- `BP_FirstPersonPlayerController.ApplyKeyPreset` : lit `KeyPreset` du GameInstance, retire les deux contextes, ajoute celui du preset. Appelée depuis BeginPlay (pin `then_2` de la Sequence) et depuis le widget : effet immédiat sans redémarrage.
- `WBP_Options` : bouton `TabTouchesBtn` (TabBar), page `TabTouches` (VerticalBox, index 1 de `TabSwitcher`), boutons `PresetAzertyBtn` / `PresetQwertyBtn` (actif en vert, via l'événement `UpdateKeyUI`), texte d'explication et tableau en lecture seule (`TouchesTable`, texte mis à jour selon le preset). `ApplyAndSave` : applique au contrôleur, charge/crée le slot `RunicOptions`, écrit `KeyPreset`, sauvegarde (Brightness conservée si le slot existe).

## Assets
Créés : `/Game/Input/IMC_KeysAzerty`, `/Game/Input/IMC_KeysQwerty`, `/Game/Input/Actions/IA_KeyBlock`. Modifiés : `WBP_Options`, `BP_RunicOptionsSave` (+`KeyPreset`), `BP_RunicGameInstance` (+`KeyPreset`, Init), `BP_FirstPersonPlayerController` (fonction + appel). Tous compilés sans erreur ni avertissement et sauvegardés.

## Réalisation
Vérifié en PIE depuis le menu principal (clics réels via widget_click) : Option ouvre `WBP_Options`, l'onglet Touches s'ouvre, clic sur QWERTY : le tableau passe à « W A S D / 1..9 » ; clic sur AZERTY ensuite (preset remis à AZERTY, Play arrêté). Vérifié : compilation propre de tous les Blueprints modifiés (retour de l'outil). Contenu des IMC créés écrit (retours « Mapping added »).

## Limites (honnêtes)
- NON testé : aucune touche simulée en jeu, pas de niveau de jeu lancé. Donc NON vérifié : Z avance/W non en AZERTY, W avance/Z non en QWERTY, runes, persistance après relance, ouverture de l'onglet depuis menu principal et depuis la pause (F1), onglet Affichage toujours fonctionnel. Le preset est resté sur AZERTY (défaut, rien changé).
- Hypothèse non validée : le masquage par priorité repose sur la consommation d'entrée d'`IA_KeyBlock` (consume par défaut) ; à confirmer en jeu. Si le masquage ne marche pas, Z/Q resteraient actifs en QWERTY.
- Le slot `RunicOptions` a été écrit par les clics QWERTY puis AZERTY (relecture du slot après relance non vérifiée).
- Étape 3 non faite : la liste « Comment jouer » de `WBP_PauseMenu` est toujours écrite à la main pour AZERTY.
- Le tableau de l'onglet affiche les mêmes touches que le preset mais en texte sans accents ; P (stats) non listé (existence non vérifiée). Le texte « Echap » dans le tableau pour la pause : Escape est mappé à IA_CancelPlacement dans IMC_Default, F1 est la pause (à vérifier).
- Les contextes sont ajoutés au BeginPlay du contrôleur de jeu uniquement ; le sous-système joueur local peut être réinitialisé au changement de niveau (rejoué par BeginPlay).
- Les valeurs défaut du bouton vert/gris à l'ouverture de l'onglet sont mises par `UpdateKeyUI` appelé au clic sur l'onglet Touches ; hors de ce clic, l'état initial des boutons est celui par défaut du widget.
- `KeyPresetW` (variable du widget) est inutilisée, à supprimer.

## Reste à faire
1. Tests en Play : clics réels, touches simulées (Z/W, runes), persistance après relance, ouverture depuis F1, onglet Affichage.
2. Mettre à jour la liste « Comment jouer » de `WBP_PauseMenu` selon le preset.
3. Relecture du preset au Construct, vérification du masquage Z/Q en QWERTY ; lister P si la touche existe.

## Vérification (PIE sur `Lvl_FirstPerson`, 2026-12-18)
Méthode : Play In Editor, touches injectées via `simulate_input` (maintien 1 s), position/vitesse du pawn relevées toutes les 0,5 s (`get_transform` mode motion) ; changement de preset par clics réels (`widget_click`) : F1, Option, onglet Touches, bouton preset, Exit, Reprendre. Contenu des 3 IMC relu via `get_input_info`.

Résultats :
- **AZERTY (défaut, slot déjà présent)** : Z avance (+X, 600 cm/s), S recule, Q va à gauche (-Y), D à droite (+Y). W et A : aucun mouvement. A n'est mappé nulle part dans `IMC_Default` : comportement voulu (pas de A en AZERTY). W est bloqué par `IA_KeyBlock` (inoffensif).
- **QWERTY, changé en jeu sans redémarrer** (F1 > Option > Touches > QWERTY > Exit > Reprendre) : W, A, S, D déplacent le pawn ; Z et Q ne bougent rien. Le masquage par `IA_KeyBlock` (priorité 10) fonctionne : l'hypothèse de la section Limites est confirmée. Pas de situation « aucun contexte » ni « deux contextes » observée.
- **Persistance** : QWERTY choisi, Stop puis Play sans ouvrir le widget : Z ne bouge pas, W avance. Preset restauré en AZERTY via le même chemin (clic en jeu, Reprendre) : W ne bouge pas, Z avance ; après un nouveau Stop/Play, AZERTY toujours actif (relu au démarrage, donc slot `RunicOptions` = AZERTY). Etat laissé : AZERTY.
- **Pause** : F1 ouvre bien le menu pause (IA_Pause). Echap est mappé sur IA_CancelPlacement dans `IMC_Default` ; il n'ouvre pas la pause (hors éditeur, seule F1 le fait). En PIE, Echap arrête simplement la session. Le texte « Pause : F1 / Echap » du tableau de l'onglet Touches est donc inexact (à corriger en « F1 »).
- Aucun correctif n'a été nécessaire sur la logique des touches ; aucun Blueprint ni IMC modifié lors de cette vérification.

Non vérifié / reste à faire :
- Sélection des runes en jeu : le mapping est lu statiquement (AZERTY : caractères du haut de rangée via `IMC_Default`, One..Nine bloqués ; QWERTY : chiffres actifs, caractères AZERTY bloqués), mais `SelectRuneByIndex` exige un bâton en main (`ObjectInHand` BP_Staff) et aucun état de rune n'a été relu. Les touches ont été envoyées sans erreur, sans preuve d'effet.
- E, I, B, X, J, Maj, Espace, clic gauche et souris : non testés en jeu (leurs mappings sont inchangés dans `IMC_Default`, non touchés par les contextes de preset).
- La liste « Comment jouer » de `WBP_PauseMenu` reste écrite à la main (« Z Q S D / flèches », « Molette, 1 à 9 ») et ne suit pas le preset : non modifiée (non triviale via l'outil). A faire : texte lié au `KeyPreset`.
- La variable inutilisée `KeyPresetW` de `WBP_Options` n'a pas été supprimée.
- Pas testé : slot `RunicOptions` totalement absent (le slot existait ; le défaut AZERTY vient de la valeur par défaut `KeyPreset` = 0).
