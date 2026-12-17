# ADR-137 — Table de craft manuelle (premières runes)

- Statut : Accepté (première version)
- Date : 2026-12-17
- Fonctionnalité : Craft à la main / introduction au crafting manuel
- Tâches roadmap : Tier 0 — fabrication des premières runes (Récolte, Transfert d'énergie)
- Complète : Partiellement (voir Limites et Reste à faire)

## Contexte

Le joueur n'avait aucune table pour fabriquer ses premières runes à la main. Le GDD prévoit que le mage guide la fabrication de deux runes (Récolte et Transfert d'énergie). Le GDD parle de « table du bâton » pour les runes et d'une « table de craft » séparée pour les autres crafts manuels ; la demande était une seule « table de craft » pour les premières runes, c'est ce qui est fait ici. Le GDD ne donne aucun coût de rune.

## Décision

- Un acteur `BP_CraftTable` posé dans le niveau, ouvert avec E.
- Recettes dans une DataTable éditable, `DT_HandRecipes`.
- Craft atomique : copie de l'inventaire et de la hotbar avant l'opération, restauration si le résultat ne rentre pas.
- Étape de quête `CraftFirstRune` avant la livraison du tier 0, sans blocage des livraisons au mage.

## Réalisation

Nouveaux assets :
- `/Game/Data/DT_HandRecipes` — valeurs PROVISOIRES :
  - `Rune_Harvest` : 5 Stone + 3 Wood -> 1 Rune de Récolte
  - `Rune_EnergyTransfer` : 5 Stone + 3 IronOre -> 1 Rune de Transfert d'énergie
- `/Game/Blueprint/Craft/BP_CraftTable`, `WBP_HandCraft`, `WBP_HandCraftRow`.
- Une instance de la table près du vieux mage dans `Lvl_FirstPerson` (-520, -720, 45), seul son acteur externe a été enregistré.

Assets modifiés :
- `DT_Items` : +2 lignes d'items de rune (icône et mesh de pierre taillée en placeholder).
- `DT_MageDialogues` : +`Intro_08_PROV`, +`Rappel_T0_03_PROV` (textes provisoires).
- `BPC_Quest` : `bRuneCrafted`, `NotifyRuneCrafted`, clé de sauvegarde `Quest.RuneCrafted`, étape `CraftFirstRune` (ignorée si tier >= 1 ou si des livraisons existent).
- `BP_FirstPersonCharacter` : cast vers `BP_CraftTable` ajouté en fin de chaîne d'interaction E.
- Les deux `WBP_IO_Factory` (`/Game/Widgets/Factory/`, `/Game/FactoryHUD/`) : libellés des deux runes.

Note technique : les paramètres d'entrée de fonction créés par l'outil MCP ne survivaient pas à un refresh. Les fonctions de `BP_CraftTable` lisent donc leurs entrées dans des variables membres `aPlayer`, `aRow`, `aIndex`, `aInv`, `aItem`, `aQty`, à renseigner avant l'appel.

### Vérifié

Sur la version finale, en Play (autosave arrêté) :
- E simulé sur la table ouvre la fenêtre ; noms et compteurs possédé/requis corrects ; « Fabriquer » désactivé quand il manque des ingrédients.
- Clic réel sur le bouton « Fabriquer » (Récolte ; la ligne Transfert avait été retirée de la fenêtre de test pour rendre le bouton non ambigu) : ingrédients consommés, rune dans l'inventaire, message affiché, compteurs rafraîchis, `bRuneCrafted` = vrai.
- Les deux recettes, appelées via `TryCraft` : succès ; second appel refusé sans doublon ; inventaire + hotbar pleins -> refus, inventaire et hotbar strictement identiques avant/après.
- Clic réel sur « Fermer » : fenêtre retirée, curseur masqué.
- E sur le vieux mage ouvre toujours son dialogue.

Sur une version intermédiaire (avant le passage aux variables membres ; `BPC_Quest` et la sauvegarde n'ont pas changé depuis) :
- `GetCurrentStep` passe de `CraftFirstRune` à `Tier0Delivery` après le craft ; tier 1 sans rune craftée -> `Tier1Delivery`.
- Sauvegarde puis chargement dans un slot temporaire (supprimé ensuite) : étape conservée, une seule table après chargement.

`Manuel.sav` et `Autosave_0.sav` : taille et date de modification inchangées.

## Limites

- Les runes fabriquées sont seulement des objets d'inventaire : elles ne débloquent et n'activent rien. Récolte et Transfert d'énergie sont déjà utilisables sur la barre de runes, craft ou pas.
- Placeholders : cube du moteur avec matériau par défaut, icône de pierre taillée pour les runes.
- L'interface affiche 2 ingrédients au maximum par recette ; `TimeToMake` n'est pas utilisé.
- Les noms affichés viennent de la map `Labels` de `BP_CraftTable` : un nouvel item de recette demande d'y ajouter son libellé.

## Reste à faire

- Non testé : E sur une machine et sur une caisse au sol après la modification du personnage (le cast ajouté est en fin de chaîne) ; affichage en jeu des deux nouvelles répliques du mage ; cas « livraisons tier 0 déjà commencées » en Play ; redémarrage complet de l'éditeur ; partie complète depuis une nouvelle partie au clavier.
- Décider des coûts définitifs, de l'effet des runes craftées (déblocage sur la barre ?) et de la séparation table du bâton / table de craft.
- Remplacer les placeholders et les textes `_PROV`.
- Supprimer les 3 nœuds isolés (non connectés, sans effet) dans l'EventGraph de `BP_CraftTable`.
