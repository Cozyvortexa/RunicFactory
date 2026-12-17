# ADR-122 — Le générateur de fortune indique la machine qu'il alimente

- Statut : Acceptée (vérifiée en Play par lecture de l'état et du texte, rendu à l'écran à confirmer)
- Date : 2026-12-16
- Fonctionnalité : générateur de fortune (`ADR/generateur-de-fortune/`)
- Tâches roadmap : M16
- Complète : ADR-038, ADR-107, ADR-110

## Contexte
Le générateur se lie à une seule machine (la plus proche non pleine dans `TargetSearchRadius`, ADR-110) et la garde tant qu'elle existe. Rien n'indiquait laquelle (limite notée dans ADR-107 et ADR-110). Au test du 16/12, une fonderie n'était pas alimentée, peut-être parce que le générateur était déjà lié à une autre machine.

## Décision
Une ligne est ajoutée au texte d'état existant, entre l'état et le stock de bois. Aucun changement au choix de la cible ni à la combustion.

| Cas | Texte affiché |
|---|---|
| Machine liée | état / `Alimente : Fonderie (4 m)` / `Bois : n` |
| Pas de machine, bois présent | `Aucune machine à portée` / `Bois : n` (ligne d'état existante, non doublée) |
| Pas de machine, à sec | `À sec : E pour charger du bois` / `Aucune machine à portée` / `Bois : 0` |

La distance est horizontale, de centre à centre, arrondie au mètre.

## Réalisation
- Seul asset modifié : `/Game/Blueprint/Factory/BP_FortuneGenerator`. Aucun C++.
- Nouvelle fonction `GetLinkLine` (sortie `Line`), appelée dans `UpdateStatusText` juste avant `Set Text` ; sa sortie est concaténée après `StatusTemp`.
- Nouvelle variable `MachineNames` (map classe -> nom affiché) : Fonderie, Forge, Scierie, Extracteur, et « Machine » pour les classes de base ou toute classe absente de la map. `DT_Items` ne contient pas de nom français, d'où cette table.
- Blueprint compilé sans erreur ni avertissement et sauvegardé. Niveau non modifié.

## Vérifications faites
En Play, avec des acteurs temporaires (disparus à l'arrêt du Play), bois mis dans l'emplacement par `LoadInventoryFromText`, puis lecture par Python de `TargetMachine`, `ManaStorage` et du texte de `StatusText`. Autosave arrêtée pendant le test ; `Manuel.sav` et `Autosave_0.sav` ont la même taille et la même date avant et après.

| Situation | Observé |
|---|---|
| Fonderie vide à 4 m, coffre à 1,5 m, pylône à 2 m, générateur à sec | cible = fonderie ; « À sec… / Alimente : Fonderie (4 m) / Bois : 0 » |
| Même générateur avec 5 bois | la fonderie passe de 0 à 46,7 mana puis se remplit ; « En marche / Alimente : Fonderie (4 m) / Bois : 4 » |
| Fonderie pleine, extracteur vide posé ensuite à 2 m | cible inchangée ; « En attente : la machine liée a assez de mana / Alimente : Fonderie (4 m) » |
| Fonderie détruite, extracteur à 2 m avec `bRequiresMana` forcé à faux | nouvelle cible = extracteur, qui reçoit du mana (73) ; « En marche / Alimente : Extracteur (2 m) / Bois : 3 » |
| Deux générateurs voisins, coffre et pylône à côté, aucune machine | aucune cible pour les deux ; « À sec… / Aucune machine à portée / Bois : 0 » |

## Constats sur le choix de la cible (non modifiés)
- Seules les classes filles de `BP_BaseFactory` peuvent être ciblées : fonderie, forge, scierie, extracteur, `BP_IO_Factory`. Ni coffre, ni pylône, ni autre générateur.
- Une machine plus proche posée après la liaison n'est pas prise, même si la cible est pleine (voulu : ADR-100, ADR-110). C'est une explication plausible de la fonderie non alimentée du 16/12 ; la partie d'origine n'a pas été rejouée.
- `FindTargetMachine` ne regarde pas `bRequiresMana` : une machine qui n'a pas besoin de mana serait ciblée et ferait brûler du bois (observé en forçant le drapeau). Sans effet aujourd'hui, toutes les classes ont `bRequiresMana` = vrai par défaut.

## Limites
- Le texte a été lu dans le composant, pas regardé à l'écran : lisibilité à trois lignes, hauteur au-dessus du cube et accents non vérifiés visuellement.
- Non testé avec une pose à la souris, ni après F5/F9. Par lecture du code (non testé) : `TargetMachine` n'est pas dans la sauvegarde du générateur, la cible est donc rechoisie après un chargement et pourrait changer. L'aperçu de pose d'une machine peut aussi être ciblé un instant (ADR-110).
- Deux machines du même type à la même distance donnent le même texte. Pas de ligne ni de surbrillance vers la machine.
- Une nouvelle classe de machine s'affichera « Machine » tant qu'elle n'est pas ajoutée à `MachineNames`.

## Reste à faire
- Regarder le texte en jeu à la souris, avec une fonderie posée à côté d'un générateur.
- Décision de design : permettre de relier manuellement le générateur, ou de le faire changer de cible ; filtrer sur `bRequiresMana` si des machines sans mana arrivent.
