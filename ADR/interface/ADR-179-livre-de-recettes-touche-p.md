# ADR-179 — Livre de recettes : ouverture par la touche P

- **Statut** : PARTIEL. Implémenté et compilé (0 erreur, 0 avertissement) ; JAMAIS testé en jeu (pas de PIE, aucune touche simulée).
- **Date** : 2026-12-19
- **Fonctionnalité** : interface (`ADR/interface/`)
- **Tâches roadmap** : V12 : P réaffectée au livre (l'utilisateur tranche : plus de statistiques sur P) ; livre de recettes
- **Complète** : ADR-178 (livre), ADR-134 (carnet, J), ADR-152 (presets AZERTY/QWERTY)

## Contexte
Le livre `WBP_RecipeBook` (ADR-178) n'avait qu'un bouton dans `WBP_PauseMenu`. L'utilisateur veut l'ouvrir avec P. Mécanisme copié sur l'inventaire (I) et le carnet (J), relus sur le graphe de `BP_FirstPersonCharacter`. ADR-054 (inventaire) est introuvable dans le dossier fourni : le mécanisme de l'inventaire a été lu dans le Blueprint, pas dans l'ADR.

## Décision
- Nouvelle action `IA_RecipeBook` (Boolean, consomme l'entrée), dossier `/Game/Input/Actions/` comme les autres.
- Mapping P -> `IA_RecipeBook` dans `IMC_Default` (contexte commun, actif dans les deux presets). Relu : P n'existe dans aucun des 3 IMC avant ; `IMC_KeysAzerty` / `IMC_KeysQwerty` ne touchent pas P (IA_KeyBlock sur W, 1-9, Z, Q, caractères AZERTY seulement). Donc aucun IMC de preset modifié.
- Mécanisme repris de l'inventaire : `CreateWidget` -> variable -> `AddToViewport` (ZOrder 0) -> `Set Input Mode Game And UI` (focus sur le widget, DoNotLock, bHideCursorDuringCapture true) -> `bShowMouseCursor` true. Fermeture : `RemoveFromParent` -> variable vidée -> `Set Input Mode Game Only` -> curseur masqué. Pas de pause du jeu (comme l'inventaire) ; pas de `Disable Input` (le carnet en met un, car sa fermeture passe par J dans le widget ; ici P doit rester lu par le personnage pour fermer).
- Blocage à l'ouverture : même test que le carnet (curseur déjà affiché OU jeu en pause), donc inventaire, menu de construction, pause, carnet ouverts bloquent P.

## Réalisation
Créé : `/Game/Input/Actions/IA_RecipeBook`. Modifiés : `IMC_Default` (+ P), `BP_FirstPersonCharacter` (variable publique `RecipeBookWidget` de type UserWidget, catégorie UI ; événements `OpenRecipeBook`, `CloseRecipeBook` ; chaîne `IA_RecipeBook` Started). Aucun nœud existant modifié (ajouts seulement).
Logique : `Started` -> Branch(IsValid(RecipeBookWidget)) : vrai -> `CloseRecipeBook` ; faux -> Branch(curseur OU pause) : vrai -> rien ; faux -> `OpenRecipeBook`.

| Élément | Fait | Vérifié |
|---|---|---|
| `IA_RecipeBook` créée, Boolean | oui | oui (relue : valueType Boolean, consume true) |
| Mapping P dans `IMC_Default` | oui | oui (retour « Mapping added », sauvegardé) ; relecture de la liste complète NON refaite après ajout |
| P absente des 3 IMC avant ajout | oui | oui (liste lue) |
| `BP_FirstPersonCharacter` compilé/sauvegardé | oui | oui : 0 erreur / 0 avertissement (retour outil, 3 lots) |
| Câblage Open (CreateWidget, classe `WBP_RecipeBook_C`) et chaîne IA | oui | oui (relu via followExec) |
| Câblage de `CloseRecipeBook` | oui | NON relu après création (connexions déclarées, compilation propre) |
| P ouvre/ferme le livre en jeu | oui (graphe) | NON |
| Curseur/mode d'entrée corrects | oui (graphe) | NON |
| Blocage inventaire/construction/pause/carnet | oui (graphe) | NON |
| Fonctionne en AZERTY et QWERTY | oui (IMC commun) | NON |

## Limites (honnêtes)
- Rien testé en jeu. Notamment : le focus clavier du widget en Game And UI peut empêcher P d'atteindre le personnage (l'inventaire fonctionne de la même façon, mais sa fermeture passe aussi par I) ; non vérifié.
- Retour : le bouton fait `RemoveFromParent` sans prévenir le personnage. Le curseur reste affiché et `RecipeBookWidget` reste valide ; le prochain P appelle `CloseRecipeBook` (nettoyage : curseur masqué, mode jeu) et n'ouvre pas ; un second P ouvre. Pas d'événement `OnClosed` (widget interdit de modification).
- Le livre ouvert depuis le bouton de la pause n'utilise pas ce chemin : `RecipeBookWidget` n'est pas renseigné. Le jeu étant en pause, P est bloqué.
- Pas d'ouverture pendant un dialogue ou un placement sans curseur : comportement non testé.
- P n'est pas ajouté à « Comment jouer » ni au tableau de l'onglet Touches (ADR-152). La fermeture par Échap n'existe pas. L'ancienne réservation de P (stats V12) n'est pas mise à jour dans la roadmap.
- Variable `RecipeBookWidget` typée UserWidget (comme `PauseMenuWidget`), non typée `WBP_RecipeBook_C`.

## Reste à faire
1. Test en jeu : P ouvre, P ferme, Retour puis P, I/B/J/F1 ouverts puis P, AZERTY et QWERTY.
2. Ajouter P au texte « Comment jouer » et à l'onglet Touches.
3. Événement `OnClosed` du widget pour remettre curseur/mode automatiquement après Retour.
4. Mettre à jour la roadmap V12 (P = livre de recettes).

## Correctif Retour 19/12
- Modifié uniquement `/Game/Widgets/Recipes/WBP_RecipeBook` : `On Clicked (BackButton)` -> `Get Player Character` -> `Cast To BP_FirstPersonCharacter` -> `CloseRecipeBook` ; sortie `CastFailed` -> `Remove from Parent` (repli). `BP_FirstPersonCharacter` non modifié.

| Élément | Fait | Vérifié |
|---|---|---|
| Câblage Retour -> Cast -> CloseRecipeBook, repli CastFailed -> RemoveFromParent | oui | oui (relu via followExec) |
| Widget compilé et sauvegardé seul | oui | oui : 0 erreur / 0 avertissement (retour outil) |
| `CloseRecipeBook` relu : Branch(IsValid) -> RemoveFromParent -> RecipeBookWidget vidé -> Set Input Mode Game Only -> bShowMouseCursor false | oui | oui (lecture du graphe, sans modification) |
| Fermer deux fois sans erreur | oui (graphe) | oui par lecture : 2e appel, IsValid faux, sortie else non branchée = rien ne s'exécute ; mais curseur/mode non réappliqués (déjà remis au 1er appel) |
| Comportement en jeu (clic Retour, curseur masqué, mode jeu, P ensuite) | oui (graphe) | NON (pas de PIE, pas de test en jeu) |

Limite : le livre ouvert depuis le bouton du menu pause ne renseigne pas `RecipeBookWidget` ; Retour y appelle `CloseRecipeBook`, qui ne fait alors rien (branche else vide), donc le widget n'est PAS retiré et le curseur/mode ne changent pas. Non traité, non testé ; à corriger (ex. repli aussi quand le widget n'est pas celui du personnage).
