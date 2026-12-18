# ADR-151 — Options : onglet Affichage (luminosité, ratio, framerate)

- **Statut** : implémenté ; testé en PIE depuis le menu principal seulement (voir Limites)
- **Date** : 2026-12-18
- **Fonctionnalité** : menu d'options (`ADR/interface/`)
- **Tâches roadmap** : M28, M29, M30
- **Complète** : ADR-111

## Contexte
`WBP_Options` (`/Game/MainMenu/WBP_Options`, partagé menu principal / pause) ne contenait qu'un cadre et `Exitbutton`.

## Décision
- Structure : `OptionsRoot` (VerticalBox) > `TabBar` (boutons d'onglet) + `TabSwitcher` (WidgetSwitcher). Page 0 = `TabAffichage`. Pour « Touches » : un bouton dans `TabBar`, une page en 2e enfant de `TabSwitcher`, OnClicked -> `SetActiveWidgetIndex(1)`.
- Luminosité : console variable `r.Gamma` = slider + 0,5 (0,5 à 1,5 ; défaut slider 0,5 = 1,0). Persistée dans le SaveGame `BP_RunicOptionsSave` (variable `Brightness`), slot `RunicOptions`.
- Démarrage : `BP_RunicGameInstance` (Event Init : `GameUserSettings.ApplyNonResolutionSettings`, puis relecture du slot `RunicOptions` et `r.Gamma`). Indépendant du widget.
- FPS : `FpsIdx` 0..5 (30, 60, 120, 144, 240, illimité = 0), SwitchOnInt -> `FpsValue` -> `SetFrameRateLimit`, `ApplyNonResolutionSettings`, `SaveSettings`. Persistance par GameUserSettings.ini.
- Ratio : `ResIdx` 0..3 (16:9 1920x1080, 16:10 1920x1200, 21:9 2560x1080, 4:3 1600x1200) ; mode : `ModeIdx` 0..2 (Fenêtré, Plein écran fenêtré, Plein écran). `ApplyBtn` : `SetScreenResolution` + `SetFullscreenMode` + `SaveSettings`, puis `ApplySettings(false)` uniquement si la ligne de commande ne contient pas « .uproject » (garde : en éditeur, y compris Standalone lancé depuis l'éditeur, on ne fait que stocker et logger).

## Ligne ini ajoutée (pour revenir en arrière)
Dans `Config/DefaultEngine.ini`, section `[/Script/EngineSettings.GameMapsSettings]` : `GameInstanceClass=/Game/MainMenu/BP_RunicGameInstance.BP_RunicGameInstance_C`. Pour annuler : supprimer cette ligne (il n'y avait pas de GameInstance personnalisé avant). Sans elle, plus de réapplication au démarrage.

## Assets
Modifié : `WBP_Options`. Créés : `BP_RunicOptionsSave`, `BP_RunicGameInstance` (`/Game/MainMenu/`). Tous compilés sans erreur ni avertissement, sauvegardés.

## Vérifié en PIE (menu principal, clics réels via widget_click)
- Bouton Option du menu principal ouvre `WBP_Options` ; onglet « Affichage », slider, boutons visibles.
- Slider à 0,9 : texte « 1,4 », `r.Gamma` lu = 1.4. Clic FPS : texte « 120 », `t.MaxFPS` lu = 120 ; illimité -> `t.MaxFPS` = 0.
- Persistance : `r.Gamma` remis à 1.0 en console, Play arrêté puis relancé : `r.Gamma` = 1.4 dès le menu principal sans ouvrir les options -> `BP_RunicGameInstance` démarre et réapplique le slot.
- Exit ramène au menu principal ; le menu Charger affiche toujours les dates des slots (le sous-système de sauvegarde n'est pas cassé par le GameInstance personnalisé).
- `ApplyBtn` en PIE : pas de crash, pas de changement de fenêtre.

## Limites (honnêtes)
- NON testé : ouverture depuis le menu pause (F1) en jeu, retour/curseur après Exit depuis la pause, effet de la luminosité sur la carte de jeu, captures avant/après (pas de capture d'écran ; seule la valeur de `r.Gamma` est lue, pas l'image), `t.MaxFPS` après relance (lu seulement dans la même session), et surtout résolution/plein écran/ratio : non validables en PIE, à tester en Standalone sans ligne `.uproject` ou packagé. Pas de confirmation de retour après 15 s, pas de VSync.
- Le slider écrit le slot à chaque mouvement (pas sur OnMouseCaptureEnd).
- Le bouton FPS démarre toujours à 60 (FpsIdx = 1) à chaque ouverture du widget ; l'affichage n'est pas relu depuis GameUserSettings.
- Le clic sur « Appliquer » en PIE a écrit 1920x1080 / Fenêtré dans GameUserSettings.ini (SaveSettings) : si vos réglages d'origine étaient différents, ils sont à revérifier ; la limite de FPS a été remise à illimité (0) et la luminosité à 1,0 après les tests.
- La garde « .uproject » est une heuristique : un Standalone lancé depuis l'éditeur ne fera jamais ApplySettings.
- Textes sans accents dans le widget.

## Reste à faire
1. Tests en jeu (pause F1, carte de jeu, Standalone/packagé) et captures.
2. Sauvegarde du slider au relâchement ; relecture de FPS/ratio/mode au Construct ; confirmation 15 s ; VSync.
3. Onglet « Touches ».
