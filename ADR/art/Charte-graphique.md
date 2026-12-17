# Charte graphique — Runic Factory

Document court de référence pour les couleurs. Dernière mise à jour : 2026-12-18 (ADR-150).

## Couleur de base du mana

| Élément | Valeur |
|---|---|
| Nom | Mana base (violet cristal) |
| Linéaire (FLinearColor) | R 0.257, G 0.121, B 0.913, A 1 |
| sRGB hexadécimal (approx.) | #8B62F5 |

Où elle vit dans le projet (source de vérité en jeu : la table `DT_Palette`) :
- Matériau des cristaux : `/Game/Fab/HandPaintedEnvironment/Assets/Materials/Summer_mat/Crystals`, paramètre `CrystalBaseColor` (même valeur ; à garder synchronisé à la main).
- DataTable `/Game/Data/DT_Palette` (struct `/Game/Data/S_PaletteRow` : `Color`, `Usage`), ligne `ManaBase`. C'est ce que lit le code.
- Consommateur actuel : `WBP_ManaBar` (`/Game/Widgets/WBP_ManaBar`) lit `DT_Palette/ManaBase` au Construct (repli codé en dur identique si la ligne manque).

## Accent de lueur des cristaux

`CrystalGlowColor` = linéaire (0.973, 0.262, 1.0), environ #FC8CFF (rose-magenta clair). Même matériau que ci-dessus. Pas encore dans `DT_Palette`.

## Règle

Toute interface ou effet lié au mana part de cette couleur (lire la ligne `ManaBase` de `DT_Palette`, ne pas recopier de valeur). Les variantes (fond, survol, texte) se dérivent de cette couleur (luminosité/opacité).

## TODO : visuels liés au mana qui n'utilisent pas encore cette couleur

Repérés rapidement dans les ADR et le README, NON modifiés (non vérifiés dans l'éditeur) :
- Jauges de mana des machines (chaque machine a sa réserve de mana, ADR-075).
- Panneau / interface des pylônes et du réseau de mana (ADR-081).
- Texte de mana dans les fenêtres de machines (ex. widgets de machines, ADR-053).
- Fenêtre de l'extracteur (`WBP_Extractor`).
- Textes flottants liés au mana, effets des runes (ADR-029, ADR-139), minimap : à vérifier s'ils affichent du mana.
- Passer `CrystalGlowColor` dans `DT_Palette` si utilisé hors du matériau.
