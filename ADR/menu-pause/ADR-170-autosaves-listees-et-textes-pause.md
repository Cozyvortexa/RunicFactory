# ADR-170 — Autosave_1/2 listées et textes « Comment jouer » de la pause

- **Statut** : PARTIEL. Implémenté, compilé (0 erreur, 0 avertissement) et sauvegardé ; aucun test en jeu, aucune capture.
- **Date** : 2026-12-18
- **Fonctionnalité** : sauvegarde, interface
- **Tâches roadmap** : M27
- **Complète** : ADR-145, ADR-148, ADR-112, ADR-152, ADR-169 (suppression)

## Contexte
L'autosave tourne en rotation sur `Autosave_0..2` (`SaveSystem.h`, `AutosaveSlotCount = 3`), mais les listes n'en montraient qu'une. La liste « Comment jouer » ne parlait qu'AZERTY et donnait Échap comme touche de pause.

## Décision
- Listes à 8 lignes : Emplacement 1 à 5, « Sauvegarde auto 1 », « 2 », « 3 » (= `Autosave_0..2`). Le mode suppression (ADR-169) s'applique aux 8 lignes, puisqu'il passe par la même fonction de clic et le même tableau de noms.
- Textes de pause, d'après ADR-112 et ADR-152 : F1 est la seule touche de pause (`IA_Pause`) ; Échap est `IA_CancelPlacement` (annule la pose) et n'ouvre pas la pause hors éditeur. **P** n'est pas mappée (retirée par ADR-112, réservée aux statistiques V12) : aucune ligne P ajoutée. Les mappings d'entrée ne sont pas modifiés.

## Réalisation
| Élément | Fait | Vérifié |
|---|---|---|
| `WBP_PauseMenu` : `Button_Slot6/7` ajoutés à `SaveRows` (enfants 6 et 7), handlers `Set aIdx` 6/7 -> `SlotRowClicked`, boucle `RefreshSlotRows` LastIndex 7, `aNames`/`aTitles` (défauts à 8 entrées) | oui | compilé, sauvegardé ; relecture CDO des défauts à l'écriture (retour de l'outil) |
| `WBP_PauseMenu` : lignes auto 2 et 3 masquées en mode Sauvegarder, visibles en Charger (copie du traitement de la ligne 6 par `Get Child At`) | oui | compilé ; non vu en jeu |
| `WBP_MainMenu` : `Button_Load6/7`, handlers -> `LoadPickedSlot`, LastIndex 7, les 3 littéraux (noms x2, titres) à 8 entrées | oui | compilé, sauvegardé ; non vu en jeu |
| Textes pause : `HowKey0` = « Z Q S D (AZERTY) / W A S D (QWERTY), flèches » ; `HowKey12` = « F1 », `HowAct12` = « Ouvrir / fermer la pause » ; `HowKey4` = « Clic droit, Échap » (annulation de pose) | oui | texte écrit (retour de l'outil) ; rendu/troncature NON vus |
| Ligne P | non ajoutée (touche non mappée) | lecture ADR-112/152, `IMC_Default` non rouvert |
| Test en jeu : listes, suppression d'une autosave, chargement d'une autosave 2 ou 3 | NON | NON |

## Limites honnêtes
- Les lignes 7 et 8 reprennent le texte/format des 6 premières via la boucle ; tout cas particulier lié à l'index 5 que je n'ai pas vu (ex. un test `== 5`) ne serait pas étendu. Non vérifié.
- Le texte de la liste n'est pas lié au preset (`KeyPreset`) : il affiche les deux dispositions en même temps. La colonne des touches est dans une `SizeBox` : le texte plus long peut être tronqué ou déborder. Pas de capture.
- Menu principal : l'état grisé de « Charger une partie » repose sur une vérification existante des 6 fichiers ; je n'ai pas vérifié si elle couvre `Autosave_1/2` (une machine avec seules ces autosaves pourrait voir le bouton grisé).
- Un chargement d'`Autosave_1/2` suit le chemin d'`Autosave_0` (emplacement courant vidé si le nom commence par Autosave, ADR-146) : supposé, non testé.
- Les widgets de suppression ajoutés (ADR-169) et ces lignes sont en fin de colonne, sans mise en forme.

## Reste à faire
Capture et test en Play (préfixe `aPrefix` de test) : 8 lignes, mode Sauvegarder/Charger, suppression d'une autosave, textes ; vérifier le grisage de « Charger une partie » ; éventuellement lier la liste « Comment jouer » au `KeyPreset`.
