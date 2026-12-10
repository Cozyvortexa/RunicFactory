# ADR-031 — Récolte maintenue, délai global et touches AZERTY

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-10
- **Fonctionnalité** : récolte manuelle et runes (`ADR/recolte-manuelle/`)
- **Tâches roadmap** : M02, M04
- **Complète** : ADR-022, ADR-028

## Contexte

Trois constats de test en jeu :
1. Le clic gauche n'appelait `Use` du bâton qu'à l'appui (pin `Started`) : il fallait recliquer pour chaque item.
2. Le délai de récolte (`LastHarvestTime`) était stocké dans chaque gisement : changer de gisement le contournait.
3. Sur un clavier AZERTY, la rangée des chiffres sans Maj envoie `& é " ' ( - è _ ç`, pas `One` à `Nine` : la touche é ne sélectionnait pas la rune 2.

## Décision

- `BP_FirstPersonCharacter` : la pin `Triggered` de `IA_LeftClick` (tirée à chaque image tant que le bouton est tenu) mène à un cast de `ObjectInHand` en `BP_Staff`, puis au message `Use`. Le chemin `Started` existant (placement, interaction) reste inchangé. Si l'objet en main n'est pas le bâton, rien ne se passe.
- `BPC_Mana` reçoit `LastHarvestTime`. `BP_MinableArea.Interact` lit et écrit cette valeur sur le composant du joueur : le délai de 2 s est global et un autre gisement ne le contourne plus. L'ancienne variable du gisement n'est plus utilisée.
- Le message « Pas assez de mana » utilise la clé `NoMana` : il se remplace au lieu de s'empiler quand le clic est maintenu.
- `IMC_Default` : en plus des touches One à Nine, les actions `IA_Rune1` à `IA_Rune9` sont mappées sur `Ampersand`, `E_AccentAigu`, `Quote`, `Apostrophe`, `LeftParantheses`, `Hyphen`, `E_AccentGrave`, `Underscore`, `C_Cedille`.

## Conséquences

- Maintenir le clic récolte un item toutes les 2 s tant qu'il y a du mana.
- Le premier appui déclenche `Use` deux fois (`Started` et `Triggered`) ; le délai et l'intervalle de transfert absorbent le doublon.
- À vérifier en jeu : que `Use` du bâton n'est pas appelé pendant la pose d'un bâtiment, et que la touche é change bien la rune.
- Reste : retirer l'ancienne variable `LastHarvestTime` des gisements.
