# ADR-107 — Le générateur de fortune affiche son état

- **Statut** : implémenté (non testé en jeu)
- **Date** : 2026-12-13
- **Fonctionnalité** : générateur de fortune (`ADR/generateur-de-fortune/`)
- **Tâches roadmap** : M16
- **Complète** : ADR-030, ADR-038, ADR-100

## Contexte
Rien ne montrait si le générateur avait du bois, une cible, ou s'il était en pause. Avec des machines qui démarrent à 0 mana (ADR-106), le joueur doit le voir.

## Décision
Un texte flotte au-dessus du générateur, tourné vers la caméra, avec une ligne d'état et le stock de bois (`Bois : n / max`).

| Priorité | Condition | Texte |
|---|---|---|
| 1 | ni bûche en réserve ni bûche entamée | À sec : E pour charger du bois |
| 2 | pas de machine liée | Aucune machine à portée |
| 3 | machine liée pleine | En attente : la machine liée a assez de mana |
| 4 | sinon | En marche |

Un texte dans le monde a été préféré au `Print String`, invisible en version Shipping.

## Réalisation
- `BP_FortuneGenerator` : composant `StatusText` (`TextRenderComponent`), 110 unités au-dessus de l'origine, masqué dans les captures de scène (donc sur la minimap).
- Fonction `UpdateStatusText`, variable `StatusTemp` ; appelée dans le Tick après `FindTargetMachine`. La logique de combustion est inchangée.
- Le fantôme de pose n'affiche rien : son Tick est désactivé et le texte est vide par défaut.
- Compilé et sauvegardé.

## Limites
- Le texte est réécrit à chaque image ; à revoir si un niveau compte beaucoup de générateurs.
- Il n'a ni fond ni limite de distance, et le rendu des accents avec la police par défaut n'est pas vérifié.
- La cible reste la machine la plus proche, sans indication de laquelle.

## Reste à faire
- Test en jeu : lisibilité du texte et passage par les quatre états.
- M16 reste ouverte pour le coût en cristaux et le mesh.

## Correction (2026-12-16)
Le libellé « En pause : machine pleine » faisait croire que le générateur était plein de bois. Il signifie en réalité que la machine liée a déjà tout son mana et n'en demande pas plus. Remplacé par « En attente : la machine liée a assez de mana » (non vérifié en jeu : longueur du texte au-dessus du cube).
