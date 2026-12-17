# ADR-135 — Livraison à la main au vieux mage et validation de tier

- **Statut** : implémenté (première version), testé en PIE avec E / J simulées et `widget_click` ; à confirmer clavier/souris en main
- **Date** : 2026-12-17
- **Fonctionnalité** : narration (`ADR/narration/`)
- **Tâches roadmap** : M23
- **Complète** : ADR-133 (vieux mage, `BPC_Quest`), ADR-134 (objectifs et compteurs), ADR-132 (inventaire affiché)

## Contexte
Les objectifs, les compteurs persistants et le dialogue existaient. Il manquait le retrait des objets de l'inventaire et le passage au tier suivant.

## Décision
- Les actions sont dans la fenêtre de dialogue existante : « Livrer » (quête acceptée, tier avec objectifs non remplis) puis « Valider le tier » (tous les objectifs remplis). Aucune des deux pendant `Intro`.
- La livraison ne lit que `Inventory` (celui de la touche I). `HotBar_storage` existe encore sur le personnage mais n'est plus affiché (ADR-049, ADR-132) : on n'y touche pas.
- Pour chaque case : `a = AddDelivered(item, quantité)` puis `RemoveItemAt(case, a)` si `a > 0`. On retire donc la quantité acceptée par le composant de quête.
- Les compteurs sont indexés par ligne `T<tier>_<Item>` : ceux d'un tier ne comptent pas pour le suivant.
- Après « Valider le tier », les deux boutons sont masqués jusqu'à la prochaine ouverture du dialogue (un second clic ne valide ni ne livre rien).

## Réalisation
Blueprint et DataTable uniquement, pas de C++, pas de changement de niveau, pas de nouvelle clé de sauvegarde.
- `/Game/Blueprint/Quest/BPC_Quest` : fonction `DeliverFromInventory(Inv: InventoryComponent) -> Message: String` (livre et renvoie le texte « livré / reste » ou « Rien à livrer. ») ; variable de travail `DeliverMsg`.
- `/Game/Blueprint/Quest/WBP_MageDialogue` : boutons `BtnLivrer` et `BtnValider`, variable `bValidated`, fonction `MajBoutons` (appelée par `Rafraichir`). Dans `Demarrer`, une séquence sans aucune ligne affiche « À suivre... ». Panneau passé en taille automatique, texte à 860 de large.
- `/Game/Data/DT_MageDialogues` : ajout de `Rappel_T1_01_PROV`, `Rappel_T1_02_PROV`, `Rappel_T2_01_PROV` (textes provisoires). Le message de validation est la première ligne de la séquence du nouveau tier.
- `DT_TierObjectives`, `WBP_EngineerNotebook`, `BP_OldMage`, `BP_FirstPersonCharacter` : non modifiés.

## Vérifications
PIE sur `Lvl_FirstPerson`, autosave arrêtée. Objets donnés, joueur placé devant le mage et certains états posés par Python ; dialogue ouvert par E simulée, boutons pressés par `widget_click`.

| Cas | Résultat |
|---|---|
| Tier 0 partiel : Pierre 100+100+30, Planches 100+20, pas de minerai | 100 pierres et 60 planches livrées exactement (restent Pierre 100+30, Planches 40+20), « Minerai de fer : encore 40 », objets non demandés intacts |
| Second clic sur « Livrer » | « Rien à livrer. », inventaire inchangé (capture regardée) |
| Ajout de 45 minerais, « Livrer » | 40 livrés, 5 restants en inventaire, « Valider le tier » apparaît, « Livrer » disparaît |
| « Valider le tier » | tier 1, message « Beau travail, le premier palier est franchi. » |
| Second clic immédiat sur « Valider le tier » | refusé (bouton masqué) |
| J après validation | « Tier 1 », 0/600, 0/400, 0/300, alors que l'inventaire contient des lingots de fer |
| Slot temporaire : tier 0 partiel sauvé, puis chargé depuis le tier 1 | tier 0, 100/60/0 et inventaire de ce moment restaurés |
| Slot temporaire : tier 1 sauvé et rechargé ; tier 2 sauvé et rechargé | tiers restaurés |
| Tier 1 : compteurs avancés par script à 495/300/200, E, « Livrer » | le complément est pris (100+5 fer sur deux cases, 100 cuivre, 100 pierre taillée) |
| Validation du tier 1 | tier 2, « Tu as fait tout ce que je savais te demander... », aucun bouton d'action (capture regardée), `IsTierComplete` faux |
| Tier 3 (aucune ligne d'objectif ni de dialogue), E | « À suivre... » et « Fermer », aucun bouton d'action |
| Message de livraison sur 5 lignes, après passage en taille automatique | tient dans le panneau (capture regardée) |

Slots temporaires supprimés, Play arrêté, aucun package non sauvegardé. `Manuel.sav` (3329 octets) et `Autosave_0.sav` (6086 octets) : même taille et même date de modification qu'au début.

## Limites
- Non testé : vrai clavier/souris (AZERTY), vrai double-clic à la souris (testé par deux pressions successives), tiers 0 et 1 joués entièrement sans aucun état posé par script (le tier 1 a été avancé par script avant la dernière livraison), redémarrage du jeu, nouvelle partie depuis le menu, menu Charger / F9, build packagé.
- Non testé : charger une partie pendant que le dialogue est ouvert.
- « Livrer » prend d'un coup tout ce qui correspond au tier : pas de choix de quantité, pas de confirmation.
- Une ligne « Livré » par case d'inventaire : un même objet réparti sur deux cases apparaît deux fois dans le message.
- Observé pendant les tests, cause non recherchée : à deux reprises, la première E simulée après fermeture d'une fenêtre par `widget_click` n'a pas rouvert le dialogue ; une E suivante l'a ouvert. Peut venir du focus de la fenêtre de test. À vérifier en main.
- Constaté dans le log, antérieur à cette tâche (ADR-133) et non corrigé : `Accessed None ... DialogueWidget` dans `BP_OldMage` à la première ouverture du dialogue (le `AND` évalue `IsInViewport` sur un widget encore nul). Sans effet visible.
- Des captures de test sont restées dans `Saved/Screenshots/` (`m23_*.png`).

## Reste à faire
- Test manuel clavier/souris.
- Corriger l'avertissement `DialogueWidget` de `BP_OldMage`.
- Objectifs et dialogues du tier 2 ; récompenses de validation (bâton, runes, déblocages du GDD).
- Relire les textes provisoires.
