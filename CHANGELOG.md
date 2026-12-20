# Space Sonar 209 : journal des modifications

## 2.0.9 (20 déc. 2026)
- Nom de fabricant « Nine Hands DSP » au lieu de « NINE HANDS | DSP » : REAPER range désormais le plugin dans le dossier « Nine Hands DSP » (il coupait l'ancien nom au « | » et affichait « NINE HANDS »). Les projets existants retrouvent le plugin normalement.

## 2.0.8 (6 déc. 2026)
- Vu-mètres (aiguille et numériques) et écran PRESETS : plus de changement de luminosité en touchant un réglage. Les verres étaient dessinés avec l'opacité du texte de l'écran PRESETS (JUCE dessine les images avec l'opacité de la dernière couleur choisie) : pendant le fondu du texte, les vitres s'éclaircissaient ou s'assombrissaient. Opacité remise à 100 % avant les verres ; vérifié au rendu (luminosité identique quel que soit l'état du texte).
- Flèches de presets (et menu, A / B, MIDI) : le nom du nouveau preset s'affiche tout de suite, sans ligne d'état d'un réglage ni étoile « modifié ».
- Changement de preset : chaque réglage passe directement à sa valeur finale (avant, tout repassait d'abord par la valeur par défaut, et le son pouvait traiter un bloc avec ces valeurs intermédiaires).

## 2.0.7 (6 déc. 2026)
- Vu-mètres IN / OUT : plus de scintillement. REAPER envoie l'audio par paquets : quand aucun paquet n'arrivait entre deux images, les barres retombaient puis remontaient à l'image suivante. L'affichage attend maintenant le paquet suivant (jusqu'à ~165 ms) au lieu de retomber.
- LED PEAK LEVEL : même correction, et elle ne clignote plus quand elle est allumée (l'intensité repartait vers le bas dès qu'elle atteignait 100 %).

## 2.0.6 (6 déc. 2026)
- Écran PRESETS : plus de scintillement en touchant un réglage. La ligne d'état clignotait (opacité 100 % / 89 % une image sur deux) et le nom du preset réapparaissait en transparence par-dessus : le fondu repartait vers le bas dès qu'il atteignait 100 %.
- La ligne d'état remplace le nom du preset tout de suite, sans fondu croisé ; à la fin du réglage elle s'efface, puis le nom du preset revient (jamais les deux textes en même temps). Chaque nouvelle valeur est redessinée aussitôt.

## 2.0.5 (6 déc. 2026)
- STACK : fond reconstruit immédiatement à la nouvelle taille (plus de bloc vide pendant le basculement).
- Dessin : le fond vient toujours du cache (plus de dessin direct de l'image 3600 px dans paint, source de scintillement).

## 2.0.4 (6 déc. 2026)
- MODE SELECTOR sans flou de mouvement.
- STACK : la fenêtre gardait l'ancien rapport de proportions et grandissait (1080 -> 1890 de large) ; la largeur est maintenant conservée.
- STACK / changement de taille : plus d'ancien fond étiré pendant le redimensionnement (scintillement de l'écran PRESETS), plus de message d'état au passage STACK.

## 2.0.3 (6 déc. 2026)
- L'aiguille s'arrête au bord du fond noir de la vitre, juste au-dessus du biseau du bas.

## 2.0.2 (6 déc. 2026)
- Aiguille du VU prolongée jusqu'à son pivot : elle sort de derrière le bord bas de la vitre à tous les angles.

## 2.0.1 (6 déc. 2026)
- Panneau STACK ramené à 3600 x 1080 (même largeur), contenu de la v1 à l'échelle exacte 2,25 sans étirement ; fenêtre avec STACK = largeur x 0,7 (60 % : 1080 x 756).

## 2.0.0 (5 déc. 2026)
- Nouveau design complet de la façade : paquet « SpaceSonar209_JUCE_Assets » (fond 3600 x 1440, sprites, verres, manifest), intégré au pixel près (écart moyen 0,2 / 255 avec le rendu de référence).
- Potards de la façade : calques 800 px du paquet (couronne et index qui tournent avec flou de mouvement, reflet et centre fixes), ombres cuites dans le fond.
- Interrupteurs du paquet : ECHO / NORMAL, MIC / P.A. / INST, H / M / L, ECHO / NORMAL (ECHO CANCEL : NORMAL = écho coupé), A / B.
- Inverseurs STACK et POWER (POWER remplace l'ancien BYPASS) ; LED PEAK LEVEL, STACK et POWER (halo dosé par Glow).
- Vu-mètres numériques IN / OUT (gauche / droite) avec voyant de crête ; VU à aiguille recalé sur la nouvelle échelle (-15 à +3).
- Écran PRESETS : nom du preset et ligne d'état au même endroit ; flèches aux bords, clic au milieu = menu des presets.
- STACK : affiche sous la façade le panneau étendu de la v1 (schéma animé, RATE RANGE, STEREO MODE, TAPE SPEED LFO, potards noirs), sans cadre, aux dimensions de la façade (3600 x 1440) ; la fenêtre double de hauteur.
- Annuler / rétablir et l'affichage du panneau STACK passent dans le menu clic droit.
- Tailles de fenêtre : 60 % = 1080 de large (minimum), 75 % = 1350, 100 % = 1800, maximum 2700 ; hauteur = largeur x 0,4 (façade) ou x 0,8 (avec STACK).

## 1.0.5 (19 nov. 2026)
- Pièces photo nettes à toutes les tailles (réduction sans crénelage), fond à 3 px par unité.

## 1.0.4
- Aiguille du VU recalée sur la photo.
