# Space Sonar 209 : journal des modifications

## 2.3.1 (25 déc. 2026)
- Une taille de fenêtre changée à la main (menu Plugin Size ou coin tiré à la souris) vaut tant que la session est ouverte, même si la fenêtre est fermée puis rouverte. Elle n'est plus enregistrée : à la réouverture du projet, la fenêtre est à la taille par défaut.

## 2.3.0 (25 déc. 2026)
- La fenêtre s'ouvre tout de suite à la bonne taille : la taille par défaut choisie, jamais une autre avant.
- Une taille changée dans une fenêtre (menu Plugin Size ou coin tiré à la souris) est gardée, à la taille exacte, et enregistrée avec le projet.
- Default Size : une taille par défaut pour ce plugin (This Plugin) ou pour tous les plugins NINE HANDS | DSP (All My Plugins). Le dernier choix gagne : il s'applique à toutes les fenêtres, dans tous les projets.
- Un preset rappelé ou une annulation ne change jamais la taille d'une fenêtre.

## 2.2.0 (25 déc. 2026)
- Presets dans un dossier : Load User Preset, Save User Preset et Preset Folder (clic sur la barre de presets ou clic droit) enregistrent et chargent autant de presets que voulu dans le dossier choisi, sous-dossiers compris. Un dossier par pédale, ou un seul pour toutes les pédales.
- Les anciens presets User 1 à 9 sont repris automatiquement dans ce dossier.
- Barre de presets : les flèches ◀ ▶ restent toujours affichées, même pendant un réglage, et parcourent les presets d'usine puis ceux du dossier.
- Le menu des presets s'ouvre centré sur la barre.
- L'écran des presets n'est plus jamais vide : le nom du preset reste affiché, suivi de « * » dès qu'un réglage a changé.
- Taille par défaut de la fenêtre : elle est gardée dans tous les cas (projet rouvert, chaîne ou preset rappelé), et les fenêtres déjà ouvertes la suivent.
- A et B gardent chacun le nom de leur preset, et UNDO fonctionne aussi avec les presets du dossier.
- Menus communs avec une majuscule à chaque mot.

## 2.1.0 (25 déc. 2026)
- Temps des têtes de lecture : tête 2 = 1,90 x et tête 3 = 2,75 x la tête 1 (au lieu de 2 x et 3 x). En NORMAL : tête 1 de 69 à 177 ms, tête 2 de 131 à 337 ms, tête 3 de 189 à 489 ms. La synchro au tempo, la ligne d'état et le schéma affichent ces temps.
- VU-mètre à aiguille : il montre le niveau écrit sur la bande (entrée + répétitions), même sur NORMAL.
- LED PEAK LEVEL : s'allume vers -2 dBFS après le réglage d'entrée et s'éclaire avec le niveau (à fond dès -1 dBFS).
- Nouveau réglage Wet Solo (panneau STACK et menu Settings) : retire le son sec, pour utiliser le plugin en départ d'effet. Il n'est pas changé par les presets.
- POWER coupé : le moteur ne calcule plus rien (charge processeur nulle) ; la bande est effacée au rallumage, comme avant.
- Potards : plus de flou de mouvement.
- Interrupteurs : la molette de la souris change de position.
- Trois presets d'usine en plus : Dotted Eighth Lead (Sync), Vocal Slap, Dub Chord Stab (ajoutés en fin de liste : les numéros de Program Change existants ne changent pas).
- Menu : noms des réglages avec une majuscule à chaque mot.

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
