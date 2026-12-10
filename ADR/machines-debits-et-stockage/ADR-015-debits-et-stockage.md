# ADR-015 — Débit de l'extracteur et capacité des stockages

- **Statut** : implémenté
- **Date** : 2026-12-10
- **Fonctionnalité** : machines, débits et stockage (`ADR/machines-debits-et-stockage/`)
- **Tâches roadmap** : M09, M10, M12

## Contexte

L'audit des Blueprints a relevé deux écarts avec le GDD :

- `BP_Extractor` produit 2,0 items/s, le GDD fixe 1 item/s au tier 1.
- `BP_BasicStorage` a `Slot number` = 30, le GDD fixe un entrepôt de 9×3 = 27 emplacements.

L'inventaire du joueur (`Inventory` dans `BP_FirstPersonCharacter`) doit aussi faire 27 emplacements, la hotbar (`HotBar_storage`) étant une barre distincte.

## Décision

- Passer le débit de `BP_Extractor` de 2,0 à 1,0 item/s (valeur par défaut de la variable de débit).
- Passer `Slot number` de `BP_BasicStorage` de 30 à 27.
- Vérifier `slotNbr` des composants du personnage : cible 27 pour `Inventory`, valeur de `HotBar_storage` notée sans la changer.
- Résultat : `BP_Extractor.ExtractionRatePerSecond` 2,0 → 1,0 ; `BP_BasicStorage.Slot number` 30 → 27 ; `BP_FirstPersonCharacter.Inventory.slotNbr` 15 → 27 ; `HotBar_storage.slotNbr` vaut 9 (inchangé, c'est la hotbar).
- Seules des valeurs par défaut changent : aucun graphe Blueprint, niveau, DataTable ni code C++ n'est touché.

## Conséquences

- Le débit du tier 1 respecte la règle ×2 par tier du GDD.
- Les entrepôts font 9×3.
- Dette éventuelle : tout besoin de logique (débit lié au mana, caisse au sol quand l'inventaire est plein) reste hors de cet ADR.
- `BP_Furnace` n'existe plus comme Blueprint : `/Game/Blueprint/BP_Furnace` et `/Game/Blueprint/Factory/BP_Furnace` ne sont que des redirecteurs. La fonderie réelle est `BP_Manual_Furnace` (`/Game/Blueprint/ManualFactory/`). Les redirecteurs sont à nettoyer.
- Une instance d'extracteur posée dans `Lvl_FirstPerson` a reçu la nouvelle valeur : le niveau n'a pas été sauvegardé, il faut le sauvegarder dans l'éditeur.
