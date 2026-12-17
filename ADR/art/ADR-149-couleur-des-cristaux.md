# ADR-149 — Couleur des cristaux : violet crépuscule et rose

- **Statut** : Accepté (vérification visuelle partielle, voir Limites)
- **Date** : 2026-12-17
- **Fonctionnalité** : Direction artistique, cristaux décoratifs de Lvl_FirstPerson (non récoltables)
- **Tâches roadmap** : Recoloration des cristaux (violet crépuscule + rose)
- **Complète** : aucune ADR précédente (modification d'un matériau Fab existant)

## Contexte

Les cristaux de /Game/FirstPerson/Lvl_FirstPerson sont des StaticMeshActor (labels `Crystal_1`, `EnvGen_Crystal_1_*`, `EnvGen_BigCrystal_*`...) qui utilisent les meshes Fab `/Game/Fab/HandPaintedEnvironment/Assets/Models/Crystal_1` à `Crystal_5`. Les 46 acteurs de Crystal_1 sont concernés, plus ceux des autres meshes.
Tous ces meshes utilisent le matériau `/Game/Fab/HandPaintedEnvironment/Assets/Materials/Summer_mat/Crystals`. Ses seuls référenceurs sont Crystal_1..5 et les cartes de démo Fab (Summer_scene). Aucun autre mesh du jeu ne le partage : un seul matériau à modifier, aucun acteur touché.
État initial : un seul nœud TextureSample (`Crystals_texture`) branché sur BaseColor, Specular, Opacity et OpacityMask. Opaque, DefaultLit, aucun paramètre, aucun emissive.

## Décision

Modifier ce matériau unique (et non les acteurs) : ajout de paramètres nommés et d'un nœud Custom HLSL « CrystalTint » qui déduit la luminance de la texture d'origine (conserve le dessin peint et les facettes), la teinte en violet, et fait virer les zones claires au rose avec un emissive rose.

## Réalisation

Asset modifié : `/Game/Fab/HandPaintedEnvironment/Assets/Materials/Summer_mat/Crystals` (compilé et sauvegardé par chemin).

Paramètres (groupe « Crystal ») :
- `CrystalBaseColor` (vecteur, linéaire) = (0.144, 0.060, 0.462), soit environ #6A45B5, violet crépuscule du corps.
- `CrystalGlowColor` (vecteur, linéaire) = (0.807, 0.107, 0.392), soit environ #E85CA8, rose des reflets et de l'emissive.
- `CrystalGlowIntensity` (scalaire) = 1.5, multiplicateur d'emissive.

Code HLSL final : `lum = dot(Tex, (0.3,0.59,0.11)); hi = smoothstep(0.5,0.95,lum); body = Base*(0.35+1.3*lum); Emis = Glow*Inten*hi; return lerp(body, Glow, hi*0.7);` BaseColor = retour, EmissiveColor = sortie Emis. Les seuils 0.5 et 0.95 règlent la quantité de rose (dans le code du nœud, pas exposés en paramètres).

Valeurs précédentes (pour revenir en arrière) : supprimer le nœud Custom et les 3 paramètres, puis rebrancher `Texture Sample (Crystals_texture)` (sortie RGB) sur BaseColor ; EmissiveColor déconnecté. Les branchements Specular/Opacity/OpacityMask n'ont pas été changés.

Collision, échelle, récoltabilité, acteurs et meshes : non modifiés. Autre changement d'état : l'éditeur avait MainMenu ouvert (propre) ; j'ai ouvert Lvl_FirstPerson pour la capture, sans rien sauvegarder dans le niveau.

Vérification visuelle : captures de l'éditeur (viewport, éclairage de jour) près de deux cristaux. Itérations : v1 violet franc avec reflets roses discrets, v2 et v3 trop roses (corps presque entièrement rose), retour à la v1 (violet dominant, reflets/bords roses, vérifié par capture). Captures : C:\dev\RunicFactory\Saved\Screenshots\Screenshot_20261217_235733.png (v1) et Screenshot_20261217_235818.png (version finale).

## Valeurs actuelles (relevées le 2026-12-18, retouchées par le développeur après la réalisation)

Lues directement dans le matériau `/Game/Fab/HandPaintedEnvironment/Assets/Materials/Summer_mat/Crystals` (espace linéaire ; hexadécimal sRGB approximatif) :
- `CrystalBaseColor` = (0.257, 0.121, 0.913, 1), soit environ #8B62F5 : violet plus clair et plus saturé que la valeur initiale.
- `CrystalGlowColor` = (0.973, 0.262, 1.0, 1), soit environ #FC8CFF : rose-magenta clair.
- `CrystalGlowIntensity` = 1.5 (inchangé).
- Seuils de rose dans le nœud Custom `CrystalTint` : `smoothstep(0.5, 0.95, lum)` (inchangés, code identique à celui de la Réalisation).

Pour restaurer sur une autre machine : ouvrir le matériau ci-dessus et saisir ces trois valeurs dans le groupe « Crystal » (ou `material.set_material_parameter` via le MCP). Les valeurs de la première version restent plus haut dans ce document (#6A45B5 / #E85CA8).

## Limites

- Vérifié uniquement en viewport éditeur, de jour, un seul angle ; non testé en Play, ni de nuit, ni les cristaux d'autres meshes (Crystal_2..5, BigCrystal) individuellement, ni les performances.
- Le rose est discret en plein jour (emissive peu visible) ; la version v1 a été préférée car v2/v3 rosissaient tout le corps. Le rapport violet/rose est très sensible au seuil de luminance de la texture.
- Le matériau est aussi utilisé par les cartes de démo Fab (Summer_scene, Overview) : leurs cristaux deviennent violets aussi (hors jeu).
- Le matériau Winter `Crystals_snowy` n'est pas modifié.
- Les valeurs de couleur sont en espace linéaire (conversion sRGB approximative).
- Le nœud HLSL (Custom) ne se prévisualise pas bien dans l'éditeur de matériaux ; positions de nœuds se chevauchant (cosmétique).

## Reste à faire

- Valider en Play et de nuit/en intérieur, ajuster `CrystalBaseColor`, `CrystalGlowColor`, `CrystalGlowIntensity` selon le goût.
- Éventuellement exposer les seuils de rose en paramètres ou ajouter un fresnel rose.
- Si le matériau Fab doit rester intact : le dupliquer en `M_Crystals_Twilight` et l'affecter aux slots de Crystal_1..5.
