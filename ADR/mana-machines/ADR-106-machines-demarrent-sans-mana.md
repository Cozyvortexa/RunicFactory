# ADR-106 — Toutes les machines démarrent sans mana

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-13
- **Fonctionnalité** : mana des machines (`ADR/mana-machines/`)
- **Tâches roadmap** : M15, M16
- **Complète** : ADR-105 ; change le point 2 d'ADR-075 (100 mana au départ)

## Contexte
ADR-075 donnait 100 mana à chaque machine posée, parce que l'interface ne montrait pas encore le mana. Elle l'affiche désormais (ADR-076, ADR-077). L'extracteur démarrait déjà à 0 (ADR-105).

## Décision
Décision du développeur (2026-12-13) : toutes les machines démarrent avec **0 mana**. Il faut les alimenter (pylône, générateur de fortune ou rune Transfert d'énergie) avant qu'elles travaillent.

## Réalisation
- `ManaStorage = 0` par défaut dans `BP_BaseFactory`, `BP_IO_Factory`, `BP_Furnace`, `BP_Forge`, `BP_Sawmill` et `BP_Extractor`. Les classes filles n'avaient pas hérité seules : chacune a été réglée puis vérifiée.
- Aucun graphe modifié. La relance à la première recharge existe déjà : `ReceiveMana` de `BP_IO_Factory` appelle `TryStartCraft` (ADR-035), et l'extracteur tourne sur une minuterie en boucle (ADR-075).

## Limites
- Deux acteurs du niveau (`__ExternalActors__/FirstPerson/Lvl_FirstPerson/`) sont restés modifiés et non sauvegardés. Ce sont probablement les machines posées à la main.
- Les sauvegardes existantes ne sont pas vérifiées : une machine sauvegardée devrait garder son mana enregistré.

## Reste à faire
- Test en jeu : poser une fonderie, y mettre du minerai sans l'alimenter (rien ne se passe, « Manque de mana »), puis l'alimenter (la fabrication démarre). Même essai avec la forge, la scierie et l'extracteur.
