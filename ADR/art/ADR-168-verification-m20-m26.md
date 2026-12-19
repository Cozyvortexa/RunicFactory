# ADR-168 — Vérification des tâches M20 (Vallée) et M26 (assets provisoires)

- **Statut** : INFORMATIF. Aucune modification du projet, constat sur l'arborescence `Content/` seulement.
- **Date** : 2026-12-18
- **Fonctionnalité** : suivi de roadmap (`ADR/art/`)
- **Tâches roadmap** : M20, M26
- **Liés** : ADR-034, ADR-046, ADR-133, ADR-141, ADR-142, R00 à R12

## Contexte
Revue des tâches marquées « En cours » avant de poursuivre. M20 et M26 n'ont pas de dossier ADR propre : on compare leur constat roadmap avec le contenu réel de `Content/`.

## Constat

### M26 — Assets provisoires (art et sons de placeholder)
- Le constat roadmap dit « les items utilisent tous le mesh Minecraft ». C'est **périmé** : `Content/Asset/Items/` contient `SM_Item_*`, `M_Item_*` et `T_Icon_*` pour les 11 items (R01 à R12, ADR-034). `Asset/Minecraft.uasset` existe encore mais n'est plus la référence des items.
- Art provisoire présent : tuyaux (`Asset/Pipe/`), établi (`Asset/Station/`, ADR-155), titre (`Asset/Title/`, ADR-156 à 158), bâton Fab.
- **Sons : aucun asset audio** (SoundWave, SoundCue, MetaSound) sous `/Game`, confirmé par requête Unreal. La partie « sons de placeholder » de M26 n'est pas commencée.

### M20 — Biome Vallée de départ
- Niveaux présents : `FirstPerson/Lvl_FirstPerson`, `Level/Lvl_AssetGallery`, `Level/Lvl_PipeSupportTest`, `MainMenu/MainMenu`.
- Arbres et rochers récoltables, collisions (ADR-141 à 143) : faits. Pas de niveau nommé « Vallée » ni de terrain dédié.
- Le constat roadmap reste exact : vraie vallée et gisements définitifs manquent. Non vérifié dans l'éditeur (contenu du niveau non lu).

## Décision
- **M20 reste « En cours »** (pas de vraie vallée).
- **M26** : proposition à valider par le développeur — passer l'art en Terminé et reporter les sons dans V16 (audio de base), ou garder « En cours » tant qu'aucun son n'existe. Le constat roadmap doit au minimum être corrigé (mesh Minecraft retiré).

## Limites
- Analyse de noms de fichiers uniquement ; ni niveau ni asset ouvert.
- Absence d'audio : requête Unreal `query_asset` (SoundWave, SoundCue, MetaSoundSource, SoundBase, récursif sous `/Game`) = 0 résultat, le 2026-12-18. Éditeur ouvert sur `/Game/MainMenu/MainMenu`.

## Reste à faire
1. Décider du sort de la partie sons de M26 (voir V16).
2. Corriger le constat M26 dans la roadmap.
3. M20 : créer la vallée et ses gisements.
