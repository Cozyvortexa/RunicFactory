# ADR-154 — Options : valeurs réelles à l'ouverture, couleurs, onglets égaux, garde ApplySettings

- **Statut** : PARTIEL. Implémenté et compilé ; vérifié en PIE depuis le menu principal seulement (voir Limites).
- **Date** : 2026-12-18
- **Fonctionnalité** : menu d'options (`ADR/interface/`)
- **Tâches roadmap** : M28, M29, M30, M31
- **Complète** : ADR-151, ADR-152, ADR-153

## Contexte
Retours : boutons preset vert vif, onglet « Affichage » plus petit que « Touches », contrôles non liés aux vraies valeurs (FPS/résolution/mode repartaient de valeurs fixes). ADR-151 avait une garde « .uproject » qui bloquait tout `ApplySettings`, même en Standalone lancé depuis l'éditeur.

## Décision
- Presets : actif violet #8B62F5 (linéaire 0,258 / 0,122 / 0,913), inactif gris clair (0,75), texte noir (noir sur violet : contraste environ 5,9 contre environ 3,6 pour le blanc ; calcul, non mesuré à l'écran).
- Onglets : les deux boutons en Fill 1, même padding de slot (4), textes en taille 20, police Regular, centrés, noirs.
- Garde ApplySettings : on saute l'application seulement si la ligne de commande contient « .uproject » ET ne contient PAS « -game ». Hypothèse : un Standalone lancé depuis l'éditeur reçoit `-game`, le PIE (viewport) non, un jeu packagé n'a pas « .uproject ».
- Au `Construct`, une `Sequence` : then_0 = chargement du slot luminosité (existant) ; then_1 = relecture de GameUserSettings : `GetFrameRateLimit` (FpsValue, FpsIdx par seuils 45/90/132/192, texte « Illimité » si 0), `GetScreenResolution` (ResX/ResY, ResIdx = préset exact sinon 4, texte « LxH » réel), `GetFullscreenMode` (ModeIdx + texte), puis `UpdateKeyUI` (preset sauvegardé).
- Clic FPS : applique immédiatement (`SetFrameRateLimit`, `ApplyNonResolutionSettings`, `SaveSettings`) ; le texte passe par le même Branch (0 = « Illimité »).

## Réalisation
`WBP_Options` compilé (0 erreur, 0 avertissement) et sauvegardé. Rien d'autre modifié.

| Contrôle | Source de la vraie valeur | Stocké | Vérifié |
|---|---|---|---|
| Luminosité | `r.Gamma` courant (variable `aGamma`, lue AVANT le chargement du slot) : slider = clamp(gamma-0,5), texte = gamma | slot RunicOptions + `r.Gamma` | PIE : `r.Gamma` mis à 1.2 avant ouverture -> slider 0,7 et texte « 1,2 » (OK). Cas 0.8 non testé. Persistance : slider à 1,2, Stop, Play sans ouvrir Options -> `r.Gamma` = 1.2 (OK) ; remis à 1,0 ensuite (lu = 1) |
| FPS | `GetFrameRateLimit` | GameUserSettings.ini | PIE : ouvert sur « 120 » (`t.MaxFPS` 120) ; clic -> 144 lu ; cycle jusqu'à « Illimité » vu ; remis à 120 (lu). Après relance NON testé |
| Résolution | `GetScreenResolution` | GameUserSettings.ini via Appliquer | PIE : affiche « 2560x1080 » (valeur réelle de la fenêtre PIE, texte du bouton), non comparée à GameUserSettings.ini ; Appliquer NON cliqué |
| Mode | `GetFullscreenMode` | GameUserSettings.ini | PIE : « Fenêtré » affiché ; changement et Appliquer NON testés |
| Preset clavier | `KeyPreset` GameInstance, `UpdateKeyUI` au Construct | slot RunicOptions | Appel ajouté ; couleurs violet/gris NON vues à l'écran, clic non retesté |
| Appliquer | `SetScreenResolution`, `SetFullscreenMode`, `SaveSettings`, `ApplySettings(false)` hors PIE | GameUserSettings.ini | NON testé (ni Standalone, ni packagé) |

## Limites (honnêtes)
- Aucune capture d'écran vue : couleurs, tailles d'onglets, contraste non vérifiés visuellement.
- Menu pause (F1) NON testé ; relance de Play pour persistance NON faite.
- Standalone non lancé : la détection `-game` est une hypothèse.
- Luminosité : toujours sauvegardée à chaque mouvement du slider (pas à OnMouseCaptureEnd) ; valeur initiale du slot absent = 0,5 sans lecture de `r.Gamma`.
- Résolution : affichée « LxH » réel, le ratio (16:9...) n'est pas affiché ; ResIdx = 4 hors préset (un clic revient au préset 1).
- État final : luminosité 1,0 (c'était 0,5 au départ, remise à 1,0 comme demandé), FPS 120 (comme trouvé), AZERTY non modifié, résolution/mode non modifiés (Appliquer non cliqué). Le slot RunicOptions a été réécrit.
- Variables mortes (`KeyPresetW`, Event Tick, Print debug) non supprimées.

## Mise à jour luminosité
Bug trouvé : l'ancien Set Value du slot déclenchait OnValueChanged et remettait `r.Gamma` avant toute lecture ; corrigé en lisant `r.Gamma` en premier (Construct -> GetConsoleVariableFloatValue -> `aGamma` -> Sequence). Effet de bord : l'ouverture réécrit le slot avec le gamma courant. Écriture au relâchement (OnMouseCaptureEnd) NON faite : le slot est toujours écrit à chaque mouvement. Captures (3) NON prises : aucun outil de capture utilisé ; menu pause F1 NON testé.

## Reste à faire
1. Captures et vérification visuelle (violet, onglets égaux).
2. Test pause F1, relance Play (persistance), Standalone pour la résolution réelle.
3. Relire la luminosité (texte et `r.Gamma`) à l'ouverture ; sauvegarde au relâchement.
4. Supprimer variables et nœuds orphelins.
