# ADR-134 — Carnet d'ingénieur : objectifs de livraison des tiers 0 et 1

- **Statut** : implémenté (première version), testé en PIE avec la touche J simulée ; à confirmer clavier/souris en main
- **Date** : 2026-12-17
- **Fonctionnalité** : narration (`ADR/narration/`)
- **Tâches roadmap** : M22
- **Complète** : ADR-133 (vieux mage, `BPC_Quest`)

## Contexte
Le joueur doit voir ce que le vieux mage lui demande et où il en est. La tâche suivante (livraison à la main et validation du tier) a besoin de compteurs persistants et d'une API.

## Décision
- Objectifs dans une DataTable. Les objets sont identifiés comme dans les inventaires : `FName`, nom de ligne de `DT_Items`.
- **Convention obligatoire** : le nom de ligne d'un objectif est `T<Tier>_<Item>` (ex. `T0_Stone`), avec `Tier` et `Item` identiques aux colonnes.
- Compteurs dans `BPC_Quest` (map `Delivered`, clé = nom de ligne), sauvegardés par les valeurs globales existantes (`Quest.Delivered.<ligne>`). Clé absente = 0. Aucun C++.
- Fenêtre modale sur `IA_Notebook` (J, libre dans `IMC_Default`). Elle ne s'ouvre pas si le curseur est déjà affiché ou si le jeu est en pause ; tant qu'elle est ouverte, l'input du personnage est désactivé.

## Réalisation
Créés :
- `/Game/Data/S_TierObjective` (`Tier`, `Item`, `Label`, `Required`).
- `/Game/Data/DT_TierObjectives` : valeurs du GDD (« Objectifs de livraison par tier », que le GDD qualifie d'arbitraires, à équilibrer).

| Ligne | Libellé | Requis |
|---|---|---|
| `T0_Stone` | Pierre | 100 |
| `T0_Plank` | Planches | 60 |
| `T0_IronOre` | Minerai de fer | 40 |
| `T1_IronIngot` | Lingots de fer | 600 |
| `T1_CopperIngot` | Lingots de cuivre | 400 |
| `T1_CutStone` | Pierre taillée | 300 |

Les six objets existent dans `DT_Items` ; aucun objet créé. Provisoires (non fournis par le GDD) : la mise en page et les textes d'état (« Va parler au vieux mage. », « À apporter au vieux mage : », « Tout est réuni ! », « Aucun objectif pour ce tier pour le moment. »).
- `/Game/Blueprint/Quest/WBP_EngineerNotebook` (textes d'état dans le graphe de `Refresh`).
- `/Game/Input/Actions/IA_Notebook` (copie de `IA_Inventory`).

Modifiés :
- `BPC_Quest` : variables `Delivered`, `ScanOk`, `ScanCount` (internes) ; fonctions ci-dessous ; `WriteToSave` / `ReadFromSave` appellent en plus `WriteDeliveredToSave` / `ReadDeliveredFromSave`.
- `IMC_Default` : mapping J -> `IA_Notebook`.
- `BP_FirstPersonCharacter` : une nouvelle chaîne de nœuds sur `IA_Notebook`, nœuds existants non modifiés.

### API (sur `BPC_Quest`, tier courant)
| Fonction | Effet |
|---|---|
| `AddDelivered(Item: Name, Qty: int) -> Accepted: int` | ajoute `min(Qty, restant)`, renvoie la quantité acceptée et diffuse `OnQuestChanged`. Renvoie 0 si quête non acceptée, `Qty <= 0`, objet non demandé ou objectif atteint. **Ne touche pas à l'inventaire.** |
| `GetRemaining(Item) -> int` | requis - livré, minimum 0 (0 si objet non demandé) |
| `GetDelivered(Item) -> int`, `GetRequired(Item) -> int` | compteurs du tier courant |
| `IsTierComplete() -> bool` | vrai si quête acceptée, au moins un objectif pour le tier et tous les restants à 0. Ne change pas le tier. |

## Vérifications
PIE sur `Lvl_FirstPerson`, autosave arrêtée.

| Cas | Comment | Résultat |
|---|---|---|
| Avant la quête, J | frappe simulée + capture regardée | « Tier 0 », « Va parler au vieux mage. », Fermer |
| I, B, F1 carnet ouvert | frappes simulées + liste des widgets | aucune autre fenêtre ouverte |
| J carnet ouvert | frappe simulée | fermé, curseur masqué |
| Quête acceptée, compteurs 37/60/12, J | état posé par appels, ouverture par J, capture regardée | icônes, libellés, 37 / 100, 60 / 60, 12 / 40 |
| Bouton Fermer | `widget_click` | fermé, curseur masqué |
| J inventaire ouvert | frappes simulées I puis J + liste des widgets | carnet non ouvert |
| Bornage | appels | avant acceptation 0 ; Plank +999 -> 60 puis 0 ; -5 -> 0 ; Gear -> 0 |
| Sauvegarde/chargement | slot temporaire : sauver 37/60/12, modifier à 57, charger deux fois | 37/60/12 |
| Ancienne sauvegarde | `Manuel.sav` chargée en lecture seule | tier 0, tous les compteurs à 0 |
| Complétion | appels | tier 0 rempli -> vrai ; `SetCurrentTier(1)` -> restants 600/400/300, faux |

Slot temporaire supprimé, Play arrêté, aucun package non sauvegardé, niveau non modifié. `Manuel.sav` (3329 octets) et `Autosave_0.sav` (6086 octets) : même taille et même date de modification qu'au début.

## Limites
- Non testé : vrai clavier/souris, clic réel sur Fermer, redémarrage du jeu, nouvelle partie depuis le menu, build packagé.
- Non testé spécifiquement : J pendant le dialogue du mage, une interface de machine, le menu construction ou le menu pause déjà ouverts. Le blocage repose sur le même test (curseur affiché ou jeu en pause) que le cas inventaire, seul testé.
- J n'est pas bloqué pendant un placement de bâtiment sans curseur (non testé).
- Échap ne ferme pas le carnet. La fermeture par J lit la touche J en dur dans le widget : remapper `IA_Notebook` ne remappe pas la fermeture.
- 4 lignes d'objectif affichées au maximum par tier (`Row0` à `Row3`). Le contenu est calculé à l'ouverture.
- Renommer une ligne de la table fait perdre son compteur sauvegardé et casse la recherche si la convention n'est plus respectée.
- En PIE, F1 active aussi le mode wireframe de l'éditeur (raccourci moteur, constaté pendant le test), indépendant de cette tâche.
- Des captures de test sont restées dans `Saved/Screenshots/` (Screenshot_20261217_1537xx / 1538xx).

## Reste à faire
- Livraison au mage : pour chaque objet, `n = min(quantité en inventaire, GetRemaining(Item))`, `a = AddDelivered(Item, n)`, puis retirer exactement `a` de l'inventaire.
- Validation : si `IsTierComplete()`, `SetCurrentTier(CurrentTier + 1)` ; ajouter les lignes `Rappel_T1` dans `DT_MageDialogues` avant, et prévoir `Rappel_T2`.
- Recettes dans le carnet (prévues au GDD), hors de cette version.
- Relire les textes provisoires et équilibrer les quantités.
