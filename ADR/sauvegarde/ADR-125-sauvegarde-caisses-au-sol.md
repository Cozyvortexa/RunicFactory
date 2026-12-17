# ADR-125 — Sauvegarde des caisses au sol

- **Statut** : implémenté, testé en PIE par appels directs au sous-système de sauvegarde (menus non cliqués)
- **Date** : 2026-12-16
- **Fonctionnalité** : sauvegarde (`ADR/sauvegarde/`)
- **Tâches roadmap** : M25
- **Complète** : ADR-039, ADR-091, ADR-093, ADR-095

## Contexte
`BP_GroundCrate` (ADR-039, créée quand l'inventaire est plein) n'implémentait pas `SaveableActor` : la caisse et son contenu n'étaient pas écrits dans la sauvegarde. C'était la question ouverte 3 d'ADR-091.

## Décision
Même mécanisme que le coffre (ADR-093), en Blueprint uniquement, sans toucher au C++ ni au format de sauvegarde (`SaveVersion` reste 1).
- Position et rotation : `FSavedActorData.Transform`, déjà géré par `URunicSaveSubsystem`.
- Contenu : clé `Slots` (`SaveInventoryToText` / `LoadInventoryFromText`).
- Échelle : clé `Scale`, réappliquée par `SetActorScale3D` (défaut 0,5). Précaution : la racine de la caisse est le mesh à l'échelle 0,5, et `SpawnActor` avec un transform peut multiplier cette échelle par celle de la racine.
- Pas de logique anti-doublon dédiée : `LoadFromSlot` détruit déjà tous les acteurs sauvegardables avant de recréer ceux du slot. Une caisse vidée se détruit dans `Interact`, elle n'est donc plus collectée par `SaveToSlot`.

## Réalisation
Seul asset modifié : `/Game/Blueprint/BP_GroundCrate` (compilé sans erreur, sauvegardé).
- Interface `SaveableActor` ajoutée.
- Variable `SaveBuf` (`Map<Name,String>`).
- `GetSaveData` : `Clear(SaveBuf)`, `Add("Slots", SaveInventoryToText(Inventory))`, `Add("Scale", SaveVector(GetActorScale3D))`, retour de `SaveBuf`.
- `ApplySaveData` : `Inventory.Init`, `LoadInventoryFromText(Inventory, FindValue("Slots"))`, `SetActorScale3D(LoadVector(FindValue("Scale"), 0.5))`.

### Vérifications faites (PIE sur `Lvl_FirstPerson`, autosave arrêtée, slots temporaires, appels Python à `SaveToSlot` / `LoadFromSlot`)
| Cas | Résultat |
|---|---|
| 2 caisses (piles partielles, case vide intercalée, lacets 37° et -80°), sauvegarde, modification du contenu et de la position d'une caisse, chargement | position, lacet, échelle 0,5 et contenu par case identiques à l'état sauvegardé |
| Même slot chargé 3 fois de suite | toujours 2 caisses, identiques, aucun doublon, échelle stable |
| Caisse vidée par `Interact` avec le joueur, puis sauvegarde et chargement | ne revient pas, l'autre caisse reste |
| Caisse supprimée (`DestroyActor`), puis sauvegarde et chargement | 0 caisse |
| Ancienne sauvegarde (copie de `Manuel.sav`, antérieure à ce changement, dans un slot temporaire) | chargement réussi |
| Même ancienne sauvegarde chargée alors qu'une caisse existe dans le monde | chargement réussi, la caisse en trop est retirée |
| Caisse créée par le vrai `BPC_GridPlacer.GiveOrDrop`, inventaires du joueur pleins (IronPlate x5), sauvegarde, 2 chargements | une seule caisse, IronPlate x5 |

Les slots de test ont été supprimés. `Manuel.sav` (3253 octets) et `Autosave_0.sav` (6086 octets) ont la même taille et la même date de modification avant et après. Aucun changement de niveau.

## Limites
- Non testé : clics réels sur « Charger » (menu pause) et « Reprendre » (menu principal) ; les deux passent par `LoadFromSlot`, qui est la fonction testée.
- Non testé : rechargement après redémarrage de l'éditeur ou du jeu, build packagé, démolition réelle à la touche F (seul `GiveOrDrop` a été appelé), caisse avec ses 27 cases remplies.
- Le comportement sans la clé `Scale` n'a pas été observé : le risque d'échelle a été traité préventivement.
- Limites héritées des helpers (ADR-095) : quantité bornée à `MaxStackSize`, item absent de `DT_Items` restauré en case vide.
- Les caisses perdues avant ce changement ne sont pas récupérables.

## Reste à faire
- Test manuel en jeu : remplir l'inventaire, démolir une machine pleine, sauvegarder, quitter, « Reprendre », ramasser la caisse.
