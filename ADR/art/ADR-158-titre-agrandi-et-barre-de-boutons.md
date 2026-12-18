# ADR-158 — Titre agrandi et barre de boutons du menu principal

Statut : Accepté (vérifié en PIE ; niveau non sauvegardé)
Date : 2026-12-18
Fonctionnalité : Menu principal (/Game/MainMenu/MainMenu, WBP_MainMenu)
Tâches roadmap : Agrandir le titre ; boutons du menu en barre en bas
Complète : ADR-156, ADR-157, ADR-148, ADR-153

## Contexte
Demande : lettres plus grandes (premier élément vu) ; boutons du menu principal sur toute la largeur en bas, sans étirement. Niveau trouvé : 63 acteurs, 43 MenuDeco_* (noms uniques, aucun doublon ni parasite) + 12 lettres. RUNIC était à X≈1690 (loin, sur la crête) et FACTORY à X≈1030, d'où la différence de taille apparente. Caméra : PlayerStart (-345, 0, 92), yaw 0, FOV horizontal 90.

## Décision
Titre : les deux mots sont dans le même plan (X≈1033, centrés en Y=0), mis à l'échelle autour de leur centre : RUNIC x1,9 (centre Z≈354), FACTORY x1,6 (centre Z≈110) ; rotation (yaw 88,7) inchangée. Cristaux MenuDeco gênants supprimés.
Barre : SizeBox_0 ancré en bas, étiré en largeur (ancres 0,1 - 1,1 ; marges 40 px gauche/droite ; hauteur 70 ; 40 px du bas). Dans HorizontalBox_0, 5 slots Fill de poids 1, centrés, contenant chacun un SizeBox (SB_Start, SB_Resume, SB_Load, SB_Option, SB_Quit) en WidthOverride 300 x HeightOverride 70 qui enveloppe le bouton (Fill dans le SizeBox) : boutons de taille identique, non étirés, répartis régulièrement. Textes centrés, même police. Logique des boutons inchangée (noms de widgets conservés).

## Réalisation
- Lettres : StaticMeshActor_25 à _36 (échelle et positions). MenuDeco supprimés (annulables par Ctrl+Z tant que le niveau n'est pas sauvegardé) : Crystal_07, 10, 13, 14, 15, 16 -> 37 MenuDeco restants.
- WBP_MainMenu compilé (0 erreur, 0 avertissement) et sauvegardé par chemin.
- Vérifié en PIE : barre en bas sur toute la largeur, 5 boutons égaux et espacés régulièrement, titre grand et lisible au-dessus, lettres au-dessus de la barre. Capture : C:\dev\RunicFactory\Saved\Screenshots\adr158_pie1.png. « Charger une partie » (adr158_pie_load.png) et « Option » (adr158_pie_option.png) s'affichent correctement, plein écran opaque, la barre n'apparaît pas par-dessus. Start/Reprendre non cliqués. PIE arrêté.
- Réglage : taille des boutons = WidthOverride/HeightOverride des SizeBox SB_* (et hauteur de la barre = hauteur de SizeBox_0) ; échelle des lettres = Scale des acteurs SM_Title_* (RUNIC 1,9 ; FACTORY 1,6), positions à rescaler autour du centre du mot.

## Limites
- Niveau MainMenu NON sauvegardé (Ctrl+S par l'utilisateur).
- Quelques cristaux MenuDeco restent près de A et Y (léger recouvrement partiel du Y en PIE).
- Fermeture du panneau Options non cliquée (PIE arrêté directement). Autres résolutions / ratios non testés (ancres utilisées). Reprendre n'a pas été vérifié grisé ou non.
- RUNIC blanc lisible sur le sable ; contraste plus faible possible sur le ciel.

## Reste à faire
- Ctrl+S sur le niveau.
- Éventuellement retirer les cristaux restants devant A/Y ; tester d'autres résolutions.
