# ADR-162 — Vérification statique de M25 (Sauvegarde et chargement) et M27 (Menu pause)

- **Statut** : PARTIEL. Vérification statique seulement (assets, compilation Blueprint, code C++, binaires) ; aucun test en jeu. Ni M25 ni M27 ne passe à Terminé.
- **Date** : 2026-12-18
- **Fonctionnalité** : sauvegarde / menu pause (`ADR/sauvegarde/`, `ADR/menu-pause/`)
- **Tâches roadmap** : M25, M27 (M28 à M31 : voir ADR-154, non traités ici)
- **Complète** : ADR-091 à 098, 111 à 120, 123, 125, 132, 144 à 148

## Contexte
M25 et M27 sont « En cours » dans la roadmap. Question : peut-on les passer à Terminé ? Vérification en lecture seule : Unreal MCP (existence, validation, état de compilation, détails Blueprint, recherche de texte dans les graphes) et lecture du code `Source/RunicFactory` et des ADR. Rien n'a été modifié, sauvegardé ni lancé (pas de PIE).

## Décision
Garder M25 et M27 « En cours ». Les assets existent et sont compilés, mais plusieurs manques annoncés sont confirmés dans les assets, et le correctif ADR-147 n'est pas compilé (indice, voir ci-dessous).

## Réalisation (constats)

| Point | Constat | Source | Statut |
|---|---|---|---|
| `WBP_PauseMenu` | existe (`/Game/Widgets/Pause/`), validation OK, `BS_UpToDate`, 0 erreur de compilation | MCP validate + get_blueprint_details | Vérifié (statique) |
| `WBP_SaveMenu` | existe (`/Game/Widgets/Save/`), validation OK, `BS_UpToDate`, 0 erreur | idem | Vérifié (statique) |
| `BP_CurrentSlotSave`, `IA_Pause`, `IA_QuickSave`, `IA_SaveMenu` | présents | query_asset | Vérifié (existence) |
| Classe C++ `URunicSaveGame` / `URunicSaveSubsystem` | présentes dans `SaveSystem.h/.cpp` | lecture du code | Vérifié (source) |
| Saveables | `GetSaveData` trouvé dans 8 Blueprints : `BP_GroundCrate`, `BP_BaseFactory`, `BP_Extractor`, `BP_FortuneGenerator`, `BP_IO_Factory`, `BP_BasicStorage`, `BP_ManaPylon`, `BP_ManaGenerator` | recherche texte | Vérifié (existence) |
| Tapis | pas de `GetSaveData` en Blueprint ; géré côté C++ (`ABeltConveyor`) selon ADR-092 | non relu en détail | Non vérifié |
| Gisements | aucun asset de gisement, ni « Deposit » ; `BP_Extractor` n'écrit que son stockage interne selon ADR-091 ; ADR-091 question ouverte 3 (gisements restants) sans réponse | recherche + ADR | Non sauvegardés (constat probable) |
| Hotbar | ADR-096 : `HotBar_storage` non sauvegardé. MAIS `HotBar_storage` est encore lu dans `BP_FirstPersonCharacter`, `BP_GroundCrate`, `BP_CraftTable` (TryCraft, GetIngredientInfo) et `WBP_Inv_Hotbar` existe encore | recherche texte | Le « caduc » n'est PAS confirmé |
| Autosave_1 et 2 | `StartAutosave` appelé dans le personnage (C++ : rotation sur N slots, défaut 3) ; mais `aNames` de `WBP_PauseMenu` et la liste de `WBP_MainMenu` contiennent seulement `Autosave_0` | defaults + recherche texte | Confirmé non listées |
| Bouton « Me débloquer » | `Text_Unstuck` / `Button_Unstuck` toujours présents dans `WBP_PauseMenu` | recherche texte | Confirmé présent |
| Protection saves corrompues (ADR-147) | code écrit (en-tête `RFS1`, CRC32, taille, ancien format GVAS). `SaveSystem.cpp` (mtime 1797561017) est plus récent que `UnrealEditor-RunicFactory.dll` (mtime 1797538003, soit ~6 h 20 plus tôt) et que `RunicFactory.exe` (~5 min plus tôt) | listing des fichiers | Probablement non compilé (indice : les mtimes de tout le dépôt ADR sont aussi groupés à cette heure, donc peut venir d'une synchronisation) |
| Contenu des options | `WBP_Options` traité par ADR-154 (M28 à M31) | hors périmètre | Non traité |
| Liste des touches écrite à la main | non inspectée dans ce passage | — | Non vérifié |

## Limites (honnêtes)
- Aucun test en jeu, aucun PIE : tout ce qui suit reste NON VÉRIFIÉ : F5/F9/F10, sauvegarde puis rechargement d'une usine complète, autosave en rotation, confirmations clavier/boutons, message de sauvegarde, rendu visuel du menu pause.
- Compilation C++ : je n'ai pas pu lancer de build. Le constat « non compilé » repose uniquement sur la comparaison de dates de fichiers (peu fiable si les dates ont été modifiées par copie). Les erreurs de compilation C++ éventuelles sont inconnues.
- Hauteur des tuyaux après chargement et marges internes de la grille d'inventaire du coffre : non vérifiables en statique.
- Je n'ai pas lu les graphes de `BP_FirstPersonCharacter` en détail : « ce que sauvegarde le joueur » est pris dans ADR-096, pas revérifié.
- Le fichier corrompu de test (ADR-146) et `RunicCurrentSlot.sav` : état disque non vérifié.

## Reste à faire
**M25**
1. Compiler le C++ (ADR-147), puis tester : chargement des anciennes saves, sauvegarde et rechargement au nouveau format, liste avec un fichier corrompu.
2. Afficher « Sauvegarde corrompue » dans les listes (pause et menu principal) au lieu d'un slot illisible.
3. Hotbar : décider. `HotBar_storage` est encore utilisé (craft, caisse au sol, personnage) : soit le sauvegarder (clé `Player.HotBar`), soit confirmer la suppression complète (ADR-049) et retirer les restes. Ne pas la déclarer caduque avant.
4. Gisements : décider si l'état restant doit être sauvegardé (ADR-091, question 3) ; le coder ou le documenter comme hors périmètre.
5. Test en jeu : hauteur des tuyaux après chargement, marges internes de la grille du coffre, confirmations clavier/boutons, autosave après 5 minutes.
**M27**
1. Lister Autosave_1 et 2 (`aNames` et `aTitles` de `WBP_PauseMenu`, liste de `WBP_MainMenu`).
2. Remplacer ou retirer le bouton temporaire « Me débloquer ».
3. Vérifier/remplacer la liste des touches écrite à la main (lecture des vraies liaisons).
4. Après compilation : test de la protection ADR-147 depuis le menu pause.
5. Tests : Échap/P, Sauvegarder puis Charger, Retour au menu, Quitter, avec le menu Options ouvert.
