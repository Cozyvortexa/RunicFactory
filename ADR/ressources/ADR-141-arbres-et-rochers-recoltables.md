# ADR-141 — Arbres et rochers récoltables au bâton

- **Statut** : implémenté, testé en partie en PIE ; à confirmer clavier/souris en main
- **Date** : 2026-12-17
- **Fonctionnalité** : ressources (`ADR/ressources/`)
- **Tâches roadmap** : non rattachée (demande directe)
- **Complète** : ADR-139 (runes, bâton)

## Contexte
Les arbres doivent donner du bois (`Wood`), les petits et moyens rochers de la pierre (`Stone`), avec le même geste que le fer et le cuivre (clic gauche, bâton, rune Récolte). Les gros rochers et les cristaux ne sont pas récoltables.

Dans `Lvl_FirstPerson`, arbres et rochers sont déjà des `StaticMeshActor` individuels, avec collision (ni foliage ni PCG pour ces meshes).

## Décision
- Ne rien placer ni convertir dans le niveau : le bâton reconnaît le décor existant au moment du clic. **Tous** les arbres et tous les rochers sous le seuil sont concernés.
- Reconnaissance par nom du static mesh : `Tree_*` et `Pine_tree*` -> bois ; `Rock_*` sous le seuil -> pierre. Le reste (dont `Crystal_*`, `Stump`, `Log`) n'est pas touché.
- **Seuil « gros rocher »** : un rocher est récoltable si la boîte englobante de l'acteur (scale compris) fait **moins de 1000 cm de large** (plus grand de X/Y) **et moins de 400 cm de haut**. Sinon il est gros. Au moment de cette ADR : 59 rochers récoltables, 120 gros. 471 arbres.
- La cible est redirigée vers un acteur relais, enfant de `BP_MinableArea`, créé à la demande à Z = -50000 (un pour le bois, un pour la pierre). La suite est le chemin de récolte existant (`Interact`), inchangé.
- Valeurs héritées de `BP_MinableArea` : quantité 1, `HarvestTickInterval` 0,2, `HarvestDuration` 0,5, `ManaCostPerTick` 2.
- Récolte **infinie**, sans épuisement ni respawn, comme le fer et le cuivre. Aucun nouvel état de sauvegarde ajouté.

## Réalisation
Blueprints uniquement. Niveau et DataTables non modifiés.

- `/Game/Blueprint/EnvObject/BP_HarvestTree` : nouveau, enfant de `BP_MinableArea`, `ItemGiveWhenMine = Wood`.
- `/Game/Blueprint/EnvObject/BP_HarvestRock` : nouveau, enfant de `BP_MinableArea`, `ItemGiveWhenMine = Stone`.
- `/Game/Blueprint/Tool/BP_Staff` : fonction `ResolveHarvestTarget` (appelée après le raycast de `Use`), variables `TreeProxy`, `RockProxy`, `MaxRockWidth` (1000), `MaxRockHeight` (400). Compile sans erreur ni avertissement, sauvegardé.

### Ajuster / ajouter
- Plus d'arbres ou de rochers : poser dans le niveau un Static Mesh Actor avec un mesh `Tree_*`, `Pine_tree*` ou `Rock_*`. Rien d'autre à faire.
- Seuil : `MaxRockWidth` / `MaxRockHeight` dans les Class Defaults de `BP_Staff` (catégorie Harvest).
- Quantité / vitesse / coût : Class Defaults de `BP_HarvestTree` et `BP_HarvestRock`.

## Vérifications
PIE sur `Lvl_FirstPerson`, autosave arrêtée. Joueur placé et orienté par script devant chaque cible ; `BP_Staff.Use` appelé par script pendant environ 4 s par cible, avec `EquippedRunes = [Harvest]` forcé sur le bâton de la session de Play.

| Cible | Résultat |
|---|---|
| Arbre `EnvGen_TreeX_102` | Bois 0 -> 4 |
| Petit rocher `EnvGen_Rock_1_502` (~393 x 151 cm) | Pierre 100 -> 104 |
| Gros rocher `EnvGen_Rock_2_302` (~1531 x 1351 cm) | rien (Pierre 104 -> 104) |
| Cristal `Crystal_2` | rien |

Capture : `Saved/Screenshots/ADR141_arbre.png` (joueur collé au tronc testé ; elle ne montre pas le compteur de bois).

Slot temporaire écrit après récolte puis supprimé ; aucune référence aux classes relais trouvée en clair dans le fichier. Play arrêté, aucun package non sauvegardé. `Manuel.sav` (3329 octets) et `Autosave_0.sav` (6086 octets) : même taille et même date de modification qu'au début.

## Limites
- Non testé : vrai clic gauche clavier/souris (c'est `Use` qui a été appelé) ; le verrou bâton/rune n'a pas été rejoué (code non modifié, mais la rune a été forcée pour le test).
- Non testé : **chargement** d'une sauvegarde après récolte. Un `LoadFromSlot("Manuel")` tenté en début de session a renvoyé `True` mais l'état des runes attendu n'est pas apparu dans la session ; non investigué faute de temps, et ce test ne valide donc rien sur le chargement. Par construction, rien n'est placé dans le niveau et les relais sont recréés à la demande.
- Non testé : fer et cuivre après la modification, Transfert d'énergie sur une machine (le raycast passe maintenant par `ResolveHarvestTarget`, qui rend l'acteur tel quel s'il n'est ni arbre ni petit rocher), build packagé. Seuls 1 arbre et 2 rochers ont été essayés.
- Le seuil est automatique : certains rochers peuvent paraître « gros » ou « petits » différemment à l'oeil.
- La progression de récolte est partagée entre tous les arbres (un seul relais), idem pour les rochers.
- Les relais sont des `BP_MinableArea` : ils apparaissent dans les `GetAllActorsOfClass(BP_MinableArea)` (extracteur, minimap). Ils sont loin sous la carte ; effet non testé.
- Un mesh renommé hors des préfixes ci-dessus ne sera plus reconnu.

## Reste à faire
- Test manuel clavier/souris, puis sauvegarder et recharger une partie.
- Cristaux récoltables (plus tard, à la demande).
- Éventuel retour visuel / sonore sur l'arbre ou le rocher visé.
