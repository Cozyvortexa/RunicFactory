# ADR-007 — Choix du port par proximité du point cliqué

- **Statut** : Accepté (implémenté)
- **Date** : 2026-12-08
- **Remplace** : la règle de sélection de `FindBeltPort` décrite dans l'ADR-003

## Contexte

Pendant le test de l'étape 3, l'aperçu partait de la case (0,0). Deux causes se cumulaient :

1. **Des ports orphelins dans le niveau.** Il y a 4 `BP_OutputPort` pour seulement 2 machines avec sortie. Certains sont des doublons de ChildActor sans machine parente (c'est le doublon déjà signalé par l'éditeur). Leur `GetGridAnchor` renvoie `bValid = false` et `Cell = (0,0)`.
2. **La règle « même machine que la case cliquée » comparait None à None.** Les `BP_IO_Factory` ne sont **pas** enregistrées sur la grille, et c'est voulu. `GetActorAtCell` renvoyait donc None, tout comme le parent d'un port orphelin. Le test d'égalité était vrai, et le port orphelin était choisi.

## Décision

`FindBeltPort` ne dépend plus de la grille pour identifier la machine. Il retient le port qui remplit toutes ces conditions :

- il est du bon type (sortie pour le départ, entrée pour l'arrivée) ;
- son `GetGridAnchor` est **valide**, ce qui écarte les ports orphelins ;
- il est à moins de `PortPickRadius` (150 uu par défaut, réglable) du point visé, en distance 2D ;
- c'est **le plus proche** de tous les ports qui passent les conditions ci-dessus.

## Conséquences

- Ça marche pour les machines enregistrées sur la grille et pour celles qui ne le sont pas (IO_Factory).
- Ça règle la limite de l'ADR-003 sur les machines à plusieurs ports du même type : c'est le port le plus proche du clic qui est pris.
- Pour une grosse machine, il faut viser près du port (moins de 150 uu). On peut augmenter `PortPickRadius` si nécessaire.
- Les anciens nœuds de comparaison (`sameMachine`, `sameCell`) sont restés débranchés dans `FindBeltPort`. On peut les supprimer.
- **À faire côté niveau** : supprimer les ports orphelins en double (par exemple `BP_OutputPort_..._1679497021`, à (-720, -915)). Ils ne gênent plus la pose, mais ils sont toujours affichés en double.
