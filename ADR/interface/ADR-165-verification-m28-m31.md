# ADR-165 — Vérification statique des tâches M28 à M31 (menu Options)

- **Statut** : PARTIEL. Vérification statique faite (lecture seule) ; aucun test visuel ni manuel effectué. Aucune des quatre tâches ne peut passer à Terminé sur la seule base statique.
- **Date** : 2026-12-18
- **Fonctionnalité** : menu d'options (`ADR/interface/`)
- **Tâches roadmap** : M28, M29, M30, M31
- **Complète** : ADR-151, ADR-152, ADR-153, ADR-154

## Contexte
Quatre tâches de la roadmap sont marquées « En cours » (luminosité, résolution/mode d'affichage, limite de framerate, onglet Touches AZERTY/QWERTY). Il fallait établir lesquelles sont réellement terminées. Méthode : lecture des Blueprints et des mappings via le MCP Unreal (opérations en lecture uniquement), recoupée avec `Config/DefaultInput.ini` et l'ADR-154. Aucun asset modifié ni sauvegardé, aucun PIE lancé.

## Décision
Aucune tâche n'est passée à Terminé. Une tâche n'est Terminée que si ses points « Reste » sont levés par un test réel. Ce qui exige un œil ou une main humaine reste « non vérifié ».

## Réalisation (constats statiques)

### Éléments communs
- `WBP_Options` : `compileStatus` = BS_UpToDate, `hasCompileErrors` = false. EventGraph de 227 nœuds.
- `BP_RunicGameInstance` : compilé sans erreur, variable `KeyPreset` (int, défaut 0), événement `Event Init` : `GetGameUserSettings` -> `ApplyNonResolutionSettings` -> `DoesSaveGameExist("RunicOptions")` -> Load -> Cast `BP_RunicOptionsSave` -> `KeyPreset` + commande console `r.Gamma <Brightness>`. La luminosité et le preset sont donc restaurés dès l'init du GameInstance, indépendamment du widget.
- `BP_FirstPersonPlayerController` compilé sans erreur, fonction `ApplyKeyPreset` présente.
- Variables de `WBP_Options` présentes : FpsIdx, FpsValue, ResIdx, ModeIdx, ResX, ResY, KeyPresetW, aGamma. Événements présents : Construct, UpdateKeyUI, ApplyAndSave, et les clics FpsBtn, ResBtn, ModeBtn, ApplyBtn, TabAffichageBtn, TabTouchesBtn, PresetAzertyBtn, PresetQwertyBtn, ainsi que BrightnessSlider OnValueChanged.
- `DefaultInput.ini` ne contient aucun mapping de jeu (ni action, ni axe) : uniquement `DefaultPlayerInputClass=EnhancedPlayerInput`, `DefaultInputComponentClass=EnhancedInputComponent`, `bF11TogglesFullscreen=True`. Les touches sont donc entièrement dans les assets IMC ; le .ini ne confirme ni n'infirme les presets.

### M28 — Luminosité
- Slider : OnValueChanged -> `Value + 0.5` -> `"r.Gamma " + ToString` -> `ExecuteConsoleCommand` ; texte via `ToText(float)` ; valeur écrite dans `BP_RunicOptionsSave.Brightness` puis `SaveGameToSlot` (slot « RunicOptions »). Plage 0,5 à 1,5 cohérente avec `Value + 0.5` (le slider 0..1 est supposé ; la plage du slider lui-même n'a pas été lue).
- Construct : `GetConsoleVariableFloatValue` -> `aGamma` -> Sequence ; relecture `Clamp(aGamma - 0.5)` -> `SetValue` du slider, et texte = `aGamma`. Conforme à l'ADR-154.
- Restauration au démarrage présente dans `BP_RunicGameInstance` (voir ci-dessus).
- Non vérifié : effet visuel réel de `r.Gamma`, cas gamma 0,8, rendu du texte, persistance après relance de l'exécutable. Limite connue : écriture du slot à chaque mouvement, pas au relâchement.

### M29 — Résolution / ratio / mode d'affichage
- Existe : ResBtn (cycle `(ResIdx+1)%4`, quatre presets avec ResX/ResY), ModeBtn (cycle `(ModeIdx+1)%3` : 3 modes), ApplyBtn : `SetScreenResolution(ResX, ResY)`, `SetFullscreenMode` (Switch sur ModeIdx), `SaveSettings`, `ApplySettings` seulement si ligne de commande ne passe pas la garde (Contains « .uproject » ET NON Contains « -game » => on saute). Au Construct : `GetScreenResolution` -> ResX/ResY -> ResIdx (préset exact sinon 4) ; `GetFullscreenMode` -> ModeIdx.
- Les presets exacts reconnus (par la formule) : 1920x1080, 1920x1200, 2560x1080, 1600x1200 ; autre = 4 (« personnalisé »). Le ratio n'est pas affiché (texte « LxH »).
- ABSENT (constaté) : aucun nœud Timer, Delay, SetTimerByEvent, ni écran de confirmation avec retour automatique après 15 s ; aucun nœud ni texte VSync (`SetVSyncEnabled` / `IsVSyncEnabled` / « VSync » : 0 occurrence dans les 93 assets scannés). Le Print String résiduel existe. Il s'agit donc d'une fonctionnalité non implémentée, pas seulement non testée.
- Non vérifié : Appliquer en Standalone ou packagé, la détection `-game`, la persistance dans GameUserSettings.ini, le rendu visuel.
- Conclusion : ne peut PAS passer à Terminé.

### M30 — Limite de framerate
- Existe : FpsBtn cycle `(FpsIdx+1)%6`, Switch -> FpsValue, `GetGameUserSettings` -> `SetFrameRateLimit(FpsValue)` -> `ApplyNonResolutionSettings` -> `SaveSettings` ; texte « Illimité » si valeur <= 0 (branch `float <= float`) ; au Construct `GetFrameRateLimit` -> FpsValue, FpsIdx par seuils (0,5 / 45 / 90 / 132 / 192) ; `BP_RunicGameInstance` appelle `ApplyNonResolutionSettings` à l'init, ce qui réapplique la limite sauvegardée au démarrage (mécanisme statique en place).
- Non vérifié : persistance réelle après relance (reste annoncé par ADR-154), contenu de `GameUserSettings.ini` (fichier de `Saved/`, non lu).
- Conclusion : implémentation complète à la lecture, mais le critère « persistance après relance » n'est pas testé. Ne passe pas à Terminé tant que non testé.

### M31 — Onglet Touches AZERTY/QWERTY
- Existe : `TabTouchesBtn`, `PresetAzertyBtn` / `PresetQwertyBtn` -> `GetGameInstance` -> Cast -> `Set KeyPreset` -> `ApplyAndSave` (+ `ApplyKeyPreset` via le contrôleur) ; `UpdateKeyUI` colore les boutons et écrit le texte ; `ApplyKeyPreset` du contrôleur retire les deux IMC puis ajoute l'un des deux avec priorité 10.
- Lecture exacte du Branch d'`ApplyKeyPreset` : condition `KeyPreset == 1` -> Add `IMC_KeysQwerty` ; sinon -> Add `IMC_KeysAzerty`. KeyPreset 0 = AZERTY (défaut), 1 = QWERTY. Cohérent avec le défaut 0.
- `IMC_Default` (base, 42 mappings) : déplacement Z/S/Q/D + flèches ; Espace = saut ; runes 1-9 mappées à la fois sur les chiffres (One..Nine) et sur les symboles AZERTY (& é " ' ( - è _ ç) ; E = interagir ; R = rotation ; Échap = annuler la pose ; X = supprimer ; B = menu construction ; I = inventaire ; J = carnet ; F1 = pause ; F10 = sauvegarde ; souris. Aucune touche P. La seule action Pause est F1 ; Échap est `IA_CancelPlacement`. Le tableau de `WBP_Options` est cohérent avec cela (lignes « Menu pause » = F1, « Annuler la pose » = Échap).
- `IMC_KeysAzerty` (10 mappings) : One..Nine et W -> `IA_KeyBlock` (consomme l'entrée). Donc en AZERTY les chiffres bruts et W sont bloqués ; les symboles & é " ' ( - è _ ç restent actifs pour les runes.
- `IMC_KeysQwerty` (13 mappings) : W = avant (Swizzle), A = gauche (Negate) ; Z, Q et les 9 symboles AZERTY -> `IA_KeyBlock`. S et D proviennent de `IMC_Default` ; les chiffres 1-9 restent mappés aux runes. Deux presets bien distincts dans l'asset.
- Touches E/I/B/X/J/R/F1/F10 : mêmes mappings dans les deux presets (lettres identiques sur les deux dispositions, non touchées par les IMC de preset) ; le fonctionnement en jeu n'a pas été testé.
- Points à confirmer (non lus) : priorité d'`IMC_Default` à l'ajout (si >= 10, les blocs `IA_KeyBlock` ne l'emporteraient pas), `IA_KeyBlock` ne portant aucune logique côté jeu. Statiquement `consumeInput = true`.
- Texte « Pause : F1 / Echap » : introuvable par recherche dans les 93 assets (0 occurrence de « Pause : »). `WBP_PauseMenu` contient « Échap, F1 » (HowKey12) avec l'action « Annuler la pose, sinon ouvrir / fermer la pause » : formulation exacte pour Échap (annule la pose, sinon ouvre/ferme la pause), à valider en jeu ; l'IMC ne mappe pourtant que F1 sur `IA_Pause`, la logique « sinon pause » d'Échap relève du code de `IA_CancelPlacement` (non lu).
- Liste « Comment jouer » du menu pause : écrite pour AZERTY selon l'ADR ; les widgets HowKey* de `WBP_PauseMenu` n'ont pas été relus ligne à ligne ; non vérifié.
- Conclusion : ne peut PAS passer à Terminé.

## Limites (honnêtes)
- Tout est statique : aucun test visuel, aucune capture, aucun PIE, aucun Standalone, aucun appui de touche réel.
- `Saved/Config/.../GameUserSettings.ini` et le slot `RunicOptions` non lus.
- Les ADR 151 à 153 n'ont pas été relus ; seul l'ADR-154 a servi de référence.
- Le nœud « Print String » et les variables mortes (KeyPresetW, Event Tick) existent toujours.
- `DefaultInput.ini` ne décrit aucune touche de jeu : le recoupement demandé ne confirme rien.

## Reste à faire
1. M28 : tester `r.Gamma` à l'écran (valeurs 0,5 / 1,0 / 1,5), relancer l'exécutable, vérifier la réouverture sur la bonne valeur ; passer Terminé ensuite.
2. M29 : implémenter la confirmation avec retour automatique après 15 s (timer + écran + restauration de la résolution/mode précédent) ; ajouter l'option VSync (`SetVSyncEnabled`, lecture `IsVSyncEnabled` au Construct, texte + sauvegarde) ; tester Appliquer en Standalone/packagé et la persistance ; afficher le ratio si exigé.
3. M30 : relancer le jeu après avoir choisi une limite et vérifier qu'elle est réappliquée (relire `GetFrameRateLimit` et `t.MaxFPS`) ; passer Terminé ensuite.
4. M31 : tester en jeu chaque touche runes 1-9 (AZERTY : & é " ' ( - è _ ç ; QWERTY : 1-9), E, I, B, X, J, R, F1, F10 ; confirmer le blocage de W en AZERTY et de Z/Q en QWERTY ; vérifier que la priorité 10 des IMC de preset l'emporte sur `IMC_Default` ; réécrire la liste « Comment jouer » pour les deux dispositions ; corriger le texte « Pause : F1 / Echap » là où il apparaît (Échap annule d'abord la pose) ; décider si P doit exister (absente de l'IMC et du tableau).
5. Nettoyage : variables et nœuds morts (KeyPresetW, Event Tick, Print String).
