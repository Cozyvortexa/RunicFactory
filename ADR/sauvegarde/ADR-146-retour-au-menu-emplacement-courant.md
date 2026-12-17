# ADR-146 — « Retour au menu » et « Reprendre » suivent l'emplacement courant

- **Statut** : implémenté, vérifié en partie en Play in Editor (voir Limites)
- **Date** : 2026-12-17
- **Fonctionnalité** : sauvegarde (`ADR/sauvegarde/`)
- **Tâches roadmap** : demande directe
- **Complète** : ADR-145, ADR-120, ADR-114

## Contexte
ADR-145 a ajouté 5 emplacements, mais « Retour au menu » (et F5) écrivait toujours dans `Manuel`, et « Reprendre » chargeait toujours `Manuel`.

## Décision
- Emplacement courant = dernier emplacement manuel chargé ou sauvegardé avec succès. Il est stocké hors des parties, dans `Saved/SaveGames/RunicCurrentSlot.sav` (classe Blueprint `BP_CurrentSlotSave`, variable `aSlot`). Aucun changement C++.
- « Retour au menu » écrit dans l'emplacement courant. S'il n'y en a pas (nouvelle partie, partie chargée d'une autosave) : premier emplacement manuel vide, qui devient courant. Si aucun n'est vide : aucune écriture, chemin d'échec d'ADR-120 avec un message renvoyant vers Sauvegarder.
- « Start » efface l'enregistrement. Charger une autosave le met à vide. Un chargement en échec ne le modifie pas (l'écriture est derrière un Branch sur le résultat).
- « Reprendre » charge l'emplacement courant s'il existe, sinon `Manuel` ; grisé si aucun des deux n'existe.

## Réalisation
Assets compilés sans erreur et sauvegardés :
- `/Game/Blueprint/Save/BP_CurrentSlotSave` (nouveau).
- `BP_FirstPersonCharacter` : événements `ResolveSaveSlot` et `RememberSlot`, variables `aTarget`, `aSlotArg`, `aPrefix` (vide, tests seulement). `QuickSaveGame` (Retour au menu, F5) passe par `ResolveSaveSlot`. F9 lit toujours `Manuel` et le rend courant s'il réussit. `LoadIfRequested` charge la valeur globale `PendingSlot`.
- `WBP_PauseMenu` : `RememberSlot` après une sauvegarde ou un chargement réussi depuis la liste ; texte « Aucun emplacement libre… ».
- `WBP_MainMenu` : `ResolveResume` (variables `aResume`, `aPrefix`), `PendingSlot`, effacement de l'enregistrement au clic sur Start.
- `WBP_SaveMenu` (F10) : « Sauvegarder » écrivait directement dans `Manuel`, il appelle maintenant `QuickSaveGame` ; « Charger » rend `Manuel` courant s'il réussit.

Vérifié en Play in Editor, clics sur les widgets, autosave arrêtée, emplacements de test préfixés `ZZT146_` :
- sauvegarde dans l'emplacement 3, puis « Retour au menu » : le fichier de l'emplacement 3 est réécrit, aucun fichier d'emplacement 1 créé ;
- arrêt puis relance de Play (nouvelle GameInstance), « Reprendre » : le journal indique `Chargement 'ZZT146_Manuel_3'` ;
- « Start » supprime `RunicCurrentSlot.sav` ;
- nouvelles parties successives + « Retour au menu » : écriture dans 1, puis 2, puis 4 (3 déjà occupé), puis 5 ;
- les 5 occupés : aucune écriture, jeu resté en pause, message « Aucun emplacement libre… » affiché.

`Manuel.sav` (3329 octets) et `Autosave_0.sav` (6086 octets) : taille et date de modification inchangées.

## Limites
- **Non testés en jeu** (câblage seulement) : chargement en échec, chargement d'une autosave puis « Retour au menu », F5, F9, menu F10, second clic qui quitte dans le cas « aucun emplacement libre », « Reprendre » grisé et repli sur `Manuel`, redémarrage complet du processus, build empaqueté.
- Les sauvegardes de test ne contenaient aucun bâtiment (0 acteur) ; la restauration du monde n'a pas été revérifiée.
- F9 charge toujours `Manuel`, pas l'emplacement courant.
- **L'éditeur a planté pendant le test d'échec de chargement** : un `.sav` de test volontairement corrompu fait tomber `URunicSaveSubsystem::GetSlotInfo` (`SaveSystem.cpp:237`, assertion `FName's 1023 max length exceeded`) dès l'ouverture de la liste des emplacements. Défaut préexistant du C++, non corrigé ici : un fichier de sauvegarde corrompu peut faire planter le jeu.
- L'éditeur étant tombé, les fichiers de test n'ont pas pu être supprimés (voir Reste à faire). Le fichier corrompu a été remplacé par une copie d'une sauvegarde de test valide. `RunicCurrentSlot.sav` a été réécrit hors de l'éditeur avec une valeur vide ; il n'a pas été relu par le jeu depuis. Il peut être supprimé sans risque.

## Reste à faire
- Supprimer dans `Saved/SaveGames` : `ZZT146_Manuel.sav`, `ZZT146_Manuel_2.sav` à `ZZT146_Manuel_5.sav`, et `RunicCurrentSlot.sav`.
- Protéger `GetSlotInfo` / `LoadFromSlot` contre un fichier corrompu (C++).
- Jouer les cas non testés ci-dessus.
