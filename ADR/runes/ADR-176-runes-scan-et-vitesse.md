# ADR-176 — Runes Scan et Gain de vitesse (BP_Staff)

- **Statut** : PARTIEL. Implémenté, compilé (0 erreur, 0 avertissement) et sauvegardé ; AUCUN test en jeu.
- **Date** : 2026-12-19
- **Fonctionnalité** : runes / bâton (`ADR/runes/`)
- **Tâches roadmap** : V01 (rune Scan, rune Gain de vitesse) ; équilibrage : E06
- **Complète** : ADR-024, ADR-029, ADR-139, ADR-017

## Contexte
Le GDD fixe : Scan « détecter les gisements et les ressources alentour », 30 mana par utilisation ; Gain de vitesse « vitesse de déplacement supplémentaire », 5 mana par seconde. Le GDD ne donne ni portée, ni durée, ni valeur de bonus. `DT_Runes` contenait déjà les lignes `Scan` (30) et `SpeedBoost` (5, continue) : aucune donnée à modifier. `BP_Staff.Use` n'est appelé que par le personnage ; sa fréquence d'appel pendant que le bouton est maintenu et l'existence d'un événement de relâchement ne sont pas connues (même incertitude que l'ADR-029). Le personnage n'a pas été modifié.

## Décision
- Nouvelle fonction `BP_Staff.HandleRuneUse(Owner)`, insérée entre `Event Use` et `GetActiveRune` : les liens existants (Récolte, Transfert) sont conservés, on ne fait qu'ajouter un maillon.
- **Scan** (rune active `Scan`) : cooldown 2 s (valeur dans le nœud, pas une variable), puis `SpendActiveRuneMana` (30 via `DT_Runes`/`TrySpend`) ; si le paiement réussit, `ScanReveal` dessine pendant `ScanDuration` (5 s) une sphère cyan de debug sur chaque `BP_MinableArea` à moins de `ScanRadius` (3000 cm) et affiche un message. **Effet minimal provisoire** : repère de debug (invisible en build Shipping), pas un vrai surlignage.
- **Gain de vitesse** (rune active `SpeedBoost`) : activation basculée (le GDD ne dit pas « maintenir »). Un appel de `Use` espacé de plus de `UsePressGap` (0,4 s) du précédent compte comme un nouvel appui et bascule ; des appels rapprochés (bouton maintenu) ne rebasculent pas. À l'activation : `OriginalWalkSpeed` mémorise `MaxWalkSpeed`, qui est multiplié par `SpeedMultiplier` (1,5, provisoire : +50 %).
- `Event Tick` appelle `SpeedTick(Delta)` : dépense `Delta × SpeedCostPerSecond` (5) via `TrySpend` sur `BPC_Mana` du porteur ; coupe si la rune active n'est plus `SpeedBoost`, si le mana manque ou si le cast échoue.
- `DeactivateSpeed` restaure `OriginalWalkSpeed` ; appelé aussi par `Event End Play` (avant le retrait du widget).

## Réalisation
Blueprint uniquement, un seul asset modifié : `/Game/Blueprint/Tool/BP_Staff`.

- Variables : `SpeedActive`, `SpeedOwner`, `OriginalWalkSpeed`, `SpeedMultiplier` (1,5), `SpeedCostPerSecond` (5), `LastUseTime`, `UsePressGap` (0,4), `LastScanTime`, `ScanRadius` (3000), `ScanDuration` (5).
- Fonctions : `HandleRuneUse`, `ScanReveal`, `ActivateSpeed`, `DeactivateSpeed`, `SpeedTick`.
- Compilation finale : 0 erreur, 0 avertissement, sauvegardé (BP_Staff seul, pas de save-all).

| Point | Vérifié |
|---|---|
| BP_Staff compile 0 erreur / 0 avertissement | oui (compilation explicite après tous les changements) |
| `Event Use` -> `HandleRuneUse` -> `GetActiveRune` (liens relus) | oui |
| Rune Récolte / Transfert inchangées en jeu | NON (liens conservés, rien rejoué) |
| Scan dépense 30 mana et dessine les sphères | NON |
| Gain de vitesse multiplie la vitesse, dépense 5/s, coupe sans mana | NON |
| Vitesse restaurée au changement de rune / fin de jeu | NON |
| Fréquence d'appel de `Use` bouton maintenu | NON (inconnue) |
| Valeur par défaut `SpeedMultiplier` = 1,5 | oui (lue) |

## Limites honnêtes
- Rien n'a été lancé en jeu (pas de PIE).
- **Les runes ne sont pas équipables** : `BPC_Quest` / `SyncRunes` / table des runes ne connaissent que `Harvest` et `EnergyTransfer` (ADR-139) ; ils n'ont pas été touchés (hors périmètre). Tant que `Scan` / `SpeedBoost` ne sont pas dans `EquippedRunes` du bâton (et dans l'objet/craft correspondant), ces effets sont inaccessibles en jeu. `WBP_RuneBar` non modifié : l'affichage des deux nouvelles runes dans la barre n'est pas vérifié.
- Scan : sphères de debug seulement ; les « ressources » (hors gisements `BP_MinableArea`) ne sont pas détectées ; cooldown 2 s en dur.
- Vitesse : l'heuristique « nouvel appui » dépend de la fréquence réelle de `Use` ; si `Use` n'est appelé qu'une fois par clic, la bascule marche ; si l'intervalle d'appels maintenus dépasse 0,4 s, cela rebascule. Pas de vrai « maintenir ».
- Si `MaxWalkSpeed` est modifié par un autre système pendant l'effet, il est écrasé à la désactivation. Fermeture brutale du jeu : la vitesse est une propriété d'instance (non sauvegardée), donc rien à restaurer sur disque.
- Mana nul à l'activation : la vitesse s'active puis se coupe au tick suivant.

## Reste à faire
1. Étendre `BPC_Quest` (OwnedRunes/EquippedRunes, `SyncRunes`, correspondance ligne -> rune, objets `Rune_Scan` / `Rune_SpeedBoost`, recettes) pour pouvoir équiper ces runes ; vérifier `WBP_RuneBar`.
2. Test en jeu : coût, vitesse, restauration, fréquence de `Use`, Récolte et Transfert non régressés.
3. Remplacer le debug du Scan par un vrai surlignage (custom depth / matériau) ; éventuellement un événement de relâchement côté personnage.
4. Équilibrage (E06) : 30 mana, 5 mana/s, +50 %, portée 3000 cm, durée 5 s, cooldown 2 s.
5. V02 (Téléportation 50 mana / 10 m, Manipulation à distance 10 mana / 20 m) : non abordée (ADR-177 non écrit).
