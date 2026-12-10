# ADR-010 — Choix de l'axe du L et connexion belt → belt (préparée)

- **Statut** : axe implémenté ; connexion belt → belt préparée, non appelée
- **Date** : 2026-12-08
- **Contexte lié** : ADR-005 (trajet en L), ADR-008 (construction du belt)

## Contexte

Le trajet en L essayait toujours « X d'abord », puis « Y d'abord » en secours.
Le joueur n'avait aucun moyen d'imposer l'autre coude, par exemple pour arriver sur un port par le bon côté.

Il faut aussi pouvoir chaîner deux belts. Cette logique doit exister avant d'être branchée au gameplay.

## Décision

### Bascule d'axe

- `BPC_GridPlacer` reçoit une nouvelle variable : `bBeltYFirst` (bool, défaut false).
- `RotatePlacement` : en `bBeltMode`, la touche de rotation inverse `bBeltYFirst` et affiche « Belt : axe X/Y en premier ». Hors mode belt, le comportement ne change pas.
- `ComputeBeltPath` essaie d'abord `bXFirst = NOT bBeltYFirst`, puis l'autre orientation en secours.
- L'aperçu du `Tick` appelle `ComputeBeltPath`, donc il bascule aussitôt.

### Connexion belt → belt (dans `BP_Belt`, pas encore appelée)

- Nouvelle variable : `NextBelt` (BP_Belt, publique, catégorie Belt).
- `ConnectToBelt(OtherBelt) → bSuccess`
  - Elle refuse un belt invalide ou le belt lui-même.
  - Elle renseigne `NextBelt`.
  - Elle déplace le dernier point de la spline sur le premier point de `OtherBelt` (en monde), pour que la sortie et l'entrée coïncident.
  - Elle recalcule ensuite `SetMaxItemNbrOnBelt`.
- `TryTransferToNextBelt() → bTransferred`
  - Si `NextBelt` est valide et que `itemIndexToAchieveTheEnd >= 0`, elle appelle le C++ `TransferItem(NextBelt, index)`.
  - Si le transfert réussit, elle remet `itemIndexToAchieveTheEnd = -1`.

`ValidOutput` et `OutputPort` ne sont pas modifiés : le flux vers les machines n'est pas touché.

## Branchement prévu (étape ultérieure)

1. Au second clic, si la case d'arrivée est occupée par un `BP_Belt` (`Grid.GetActorAtCell`), appeler `NouveauBelt.ConnectToBelt(BeltExistant)`. Il faudra autoriser cette case dans `ValidatePathTemp`.
2. Dans le Tick de `BP_Belt`, quand un item atteint la fin et que `NextBelt` est valide, appeler `TryTransferToNextBelt` au lieu de passer par le port.

## Conséquences

- Pas de rotation des bâtiments pendant le mode belt. Ce n'était de toute façon pas pertinent.
- `TransferItem` côté C++ ne vérifie pas `MaxItemNbrOnBelt` chez le receveur, sauf si `ReceiveItem` le fait. C'est à vérifier au branchement.
