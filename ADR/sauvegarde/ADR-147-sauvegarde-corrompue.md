# ADR-147 — Ne plus planter sur une sauvegarde corrompue

- Statut : codé, en attente de compilation et de test
- Date : 2026-12-17
- Fonctionnalité : sauvegarde
- Tâches roadmap : M25
- Complète : ADR-091, ADR-145, ADR-146

## Contexte

Pendant les tests de l'ADR-146, un `.sav` de test corrompu a fait planter l'éditeur dès l'ouverture de la liste des emplacements (`URunicSaveSubsystem::GetSlotInfo`, `SaveSystem.cpp:237`). `UGameplayStatics::LoadGameFromSlot` désérialise le fichier sans en vérifier l'intégrité. `LoadFromSlot` avait le même appel.

## Décision

Vérifier les octets avant de les donner à Unreal.

- Nouvelles sauvegardes : en-tête de 12 octets (`RFS1`, CRC32, taille), suivi du SaveGame Unreal inchangé.
- Sauvegardes existantes (sans en-tête) : acceptées si elles commencent par `GVAS` et finissent par la propriété `None` + 4 octets nuls. Vérifié sur `Manuel.sav` et `Autosave_0.sav`.
- Sinon : erreur dans le log (`LogRunicSave`), `GetSlotInfo` et `LoadFromSlot` renvoient faux, rien n'est désérialisé ni détruit dans le monde.

## Réalisation

Seul `Source/RunicFactory/Private/SaveSystem.cpp` est modifié (`WriteSaveFile`, `ReadSaveFile`, trois appels remplacés). Aucun changement de header ni d'API Blueprint.

## Limites

- Pas encore compilé ni testé en jeu.
- Pour les anciens fichiers sans en-tête, le contrôle ne porte que sur le début et la fin : une corruption au milieu peut passer. Ils sont protégés complètement dès qu'ils sont réécrits.
- Une sauvegarde écrite au nouveau format n'est pas lisible par une version du jeu antérieure à ce correctif.
- `RunicCurrentSlot.sav` (ADR-146) est lu côté Blueprint et ne passe pas par ce contrôle.

## Reste à faire

- Compiler, puis tester : charger les saves existantes, sauvegarder/recharger au nouveau format, ouvrir la liste avec un fichier corrompu.
- Afficher « Sauvegarde corrompue » dans la liste des emplacements à la place de l'affichage d'un slot illisible.
