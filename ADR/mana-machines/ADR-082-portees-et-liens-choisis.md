# ADR-082 — Portées visibles, liens choisis par le joueur, mode aperçu (C++)

- **Statut** : C++ écrit, à compiler (éditeur fermé) ; partie Blueprint à faire après compilation
- **Date** : 2026-12-11
- **Fonctionnalité** : réseau de mana (`ADR/mana-machines/`)
- **Tâches roadmap** : M17
- **Complète** : ADR-078, ADR-079

## Contexte
Premier test en jeu du réseau (ADR-078 à 081) :
- **Fonctionne** : les arcs, l'alimentation des machines, la coupure du réseau quand on détruit le générateur, sa remise en marche quand on le repose et qu'on relance, le remboursement des pylônes et du générateur, et la jauge de mana qui tombe à zéro quand la machine n'est plus alimentée.
- **Problème 1** : on ne peut pas savoir quelle est la portée d'un pylône.
- **Problème 2** : on ne peut pas choisir quel pylône est relié à quel pylône. Le réseau relie tout seul les paires les plus proches, sans possibilité de s'y opposer.
- **À éclaircir** : la fonderie s'arrête de produire dans le montage testé, et le développeur ne sait pas si des valeurs de transfert existent. Voir « Reste à faire ».

## Décision
Trois ajouts dans `ManaNetwork.h` / `ManaNetwork.cpp`.

### 1. Portées visibles
- `AManaPylon::SetRangeVisible(bool)` affiche ou masque deux disques plats au sol :
  - la portée de liaison entre pylônes (`LinkRange`) ;
  - la portée de raccordement des machines (`MachineRange`).
- Les matériaux `LinkRangeMaterial` et `MachineRangeMaterial` sont réglables en Blueprint (translucides, deux couleurs distinctes).
- Usage prévu : pendant la pose (aperçu) et tant que le panneau du pylône est ouvert, avec une case à cocher « Afficher la portée ».

### 2. Mode aperçu
- `SetPreviewMode(bool)` sur le pylône et sur le générateur.
- En aperçu, l'acteur se retire du réseau : il ne prend pas de connexion ni de place chez les pylônes existants et ne produit pas de mana. Le pylône montre ses disques de portée.
- À appeler avec vrai depuis `SetPreviewState` et avec faux quand le bâtiment est posé (`OnPlaced`).

### 3. Liens choisis
- Chaque pylône garde une liste de liens interdits (symétrique).
- Fonctions : `GetCandidatePylons` (pylônes à portée, du plus proche au plus loin), `IsLinkBlocked`, `SetLinkBlocked(Autre, bool)`, `IsLinkedTo`.
- Le calcul du réseau ignore les paires interdites. Les liaisons se rangent alors parmi les autres pylônes à portée, dans la limite de `MaxPylonLinks`.
- Le joueur reste en liaison automatique par défaut et peut couper un lien (ou le rétablir) depuis le panneau du pylône : une liste des pylônes à portée avec un bouton Lier / Délier.

### 4. Valeurs de transfert
- `UManaNetworkSubsystem::GetSupplyRate(Machine)` renvoie le mana par seconde livré à la machine lors de la dernière évaluation (0 si coupée ou non raccordée), et `GetPylonOf(Machine)` le pylône auquel elle est reliée.
- Usage prévu : dans le panneau des machines, afficher « Réseau : +20 mana/s » ou « Non raccordée ».

## Conséquences
- Nouvelles `UFUNCTION` : fermer l'éditeur, recompiler et rouvrir.
- Un lien interdit disparaît des arcs au prochain recalcul (immédiat, le calcul est relancé à la volée).
- Les liens interdits ne sont pas sauvegardés : ils suivent la sauvegarde générale (M25).

## Réalisation
- `Source/RunicFactory/Public/ManaNetwork.h` et `Source/RunicFactory/Private/ManaNetwork.cpp` modifiés.
- **Blueprint (à faire après compilation)** :
  1. Matériaux de portée ; `BP_ManaPylon.SetPreviewState` → `SetPreviewMode`, `OnPlaced` → `SetPreviewMode(false)` ; même chose pour `BP_ManaGenerator`.
  2. `WBP_ManaPylon` : case « Afficher la portée », liste des pylônes à portée avec Lier / Délier.
  3. Panneau des machines : ligne « Réseau » (pylône, apport).

## Reste à faire
- Comprendre pourquoi la fonderie s'arrête dans le montage testé : elle dépense 10 mana par craft (`EnergyCostPerCraft`), quelle que soit la durée du craft, alors que le réseau lui livre `ManaDemandPerSecond` (20 mana/s). Une recette rapide consomme plus vite que le réseau ne livre (0,2 s par craft = 50 mana/s). Voir ADR suivant.
