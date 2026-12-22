# NOCLIP 1.1.0 · M-VAVE FM-1

NOCLIP transforme le FM-1 en synthétiseur polyphonique à **23 moteurs**. Choisis un son parmi plus de 400 presets, joue un accord, enregistre une boucle et accompagne une piste envoyée par ton ordinateur en USB. Le mixeur du FM-1 permet de doser les deux sources au casque.

[Installer NOCLIP](https://isaacdemeers.github.io/noclip/) · [Éditeur](https://isaacdemeers.github.io/noclip/webapp/editor/) · [Visuel The Firmware Hub](docs/noclip/card.jpg) · [Compilation](BUILDING.md) · [Licences héritées de Felucca](LICENSING.md) · [Publication](#publication)

![Simulation du démarrage de NOCLIP et de l’éclairage du clavier](docs/noclip/intro.gif)

## Nouveautés de la version 1.1.0

- **Séquenceur** — joue librement dans NOTES et appuie sur EDIT pour écrire. Dans PATTERN, PRESETS choisit A ou B et SHIFT + PRESETS règle l’alternance automatique. Seul le motif actif est sauvegardé.
- **Punch-in FX** — maintiens FX et utilise les neuf touches noires intérieures pour appliquer les effets pendant le jeu.
- **Arpégiateur** — les notes communes aux accords successifs restent actives lorsque tu relâches la première touche.
- **Écran** — nouvelle animation de démarrage, sept couleurs d’accent et barre de batterie continue avec un indicateur USB clignotant.

Sauvegarde tes projets dans l’éditeur avant la mise à jour. Sur le FM-1, un appui prolongé sur REC efface le motif actif.

## Guide des fonctionnalités

[Accueil et installation](README.md) · [Commandes](#commandes) · [Moteurs](#les-23-moteurs) · [Modulation](#modulation) · [Effets](#effets-et-filtres) · [Séquenceur](#séquenceur) · [USB](#audio-usb-et-mixeur) · [MIDI](#midi) · [Réglages](#personnalisation) · [Sauvegardes](#sons-projets-et-éditeur)

Les noms en gras reprennent les commandes du FM-1. **K1 à K4** désignent les quatre potentiomètres de gauche à droite. Une flèche indique une suite d’actions. Le signe **+** indique les commandes à utiliser ensemble.

## De Clipper à NOCLIP

NOCLIP reprend le mode synthétiseur de Clipper 1.3.1. Le séquenceur pilote un instrument, qui peut combiner deux sons. Les quatre pistes, la boîte à rythmes et le mode SONG de SLOOP restent hors de cette configuration. Un projet SLOOP chargé dans ce mode joue uniquement sa première piste.

| Domaine | Base Clipper | Évolution NOCLIP |
| --- | --- | --- |
| Jeu | 23 moteurs, sons d’usine, deux parties, arpégiateur | Deux touches SHIFT, neuf raccourcis et retour aux valeurs par défaut |
| Navigation | Boutons de famille et pages parcourues avec SELECT | Tempo sur HOME avec SHIFT + SELECT, menu HOME en colonnes |
| Écran | Courbes, oscilloscope, clavier et grille de notes | Intro synchronisée, colonnes colorées, listes et curseurs animés, aide contextuelle |
| Filtres | Un réglage de filtre sur le son et un sur le master | Deux limites LP et HP liées dans chaque page |
| Séquenceur | Enregistrement, accords, édition par note, K4 FORCE | K4 MOVE déplace la note ou l’accord. La vélocité reste accessible par pas |
| Audio | Capture du synthé en USB | Lecture depuis l’ordinateur et mixage local SYNTH / USB |
| MIDI | CC associés aux paramètres, contrôle externe et MPE | Mode KNOB avec un numéro fixe par commande physique |
| Éditeur et mise à jour | Édition Web MIDI, bibliothèques, sauvegarde et installation | Identité NOCLIP sur l’appareil, les ports USB et les pages web |

## Commandes

| Geste | Résultat |
| --- | --- |
| HOME | Retrouver le son, sa famille, son numéro, son moteur et l’oscilloscope. K1 à K4 modifient ses paramètres principaux |
| PRESETS / ALGORITHM | Parcourir les sons / changer de famille. Dans NOTES, PRESETS règle le zoom |
| ENV, LFO, FX, SEL, EDIT, GLO, SAVE, ARP, SEQ | Ouvrir la famille correspondante. Tourner SELECT pour parcourir ses pages |
| SELECT seul sur HOME | Envoyer la commande MIDI en mode KNOB sans toucher au tempo |
| SHIFT + SELECT sur HOME | Régler le tempo. Dans les menus, SELECT conserve son rôle de navigation |
| SHIFT + rotation de K1 à K4 | Rétablir le réglage associé sur HOME, dans les pages de paramètres ou le mixeur |
| SHIFT + GLO | Ouvrir ou quitter le mixeur |
| HOME maintenu | Ouvrir les sept sections de personnalisation |
| OCT− / OCT+ | Changer l’octave du clavier en jeu |

### Deux SHIFT et neuf raccourcis

La première et la dernière touche noire, **Fa♯3 et Fa♯5**, servent de SHIFT. Les deux s’éclairent ensemble. Si tu maintiens les deux, SHIFT reste actif jusqu’au dernier relâchement. Ces touches physiques sont réservées aux commandes. Les deux notes restent jouables par MIDI.

1. Ouvre la page à mémoriser, par exemple **FX → DLY**.
2. Maintiens SHIFT et l’une des neuf touches noires intérieures pendant environ 0,7 s. **SHORTCUT SAVED** confirme l’enregistrement et remplace l’affectation précédente.
3. Depuis une autre page, maintiens SHIFT et donne une impulsion sur cette même touche. La page revient au relâchement, sans déclencher de note.

Les touches blanches restent jouables. Une note noire commencée avant SHIFT se termine normalement. Les raccourcis vers les pages propres à FMX demandent que ce moteur soit actif.

## Jeu et accordage

- **EDIT → VOICE** propose POLY, MONO, LEGATO et UNISON, avec portamento, allocation des voix, désaccord, unisson polyphonique à deux ou quatre voix par note, largeur stéréo et variations VINTAGE. La configuration standard offre huit voix. Les variantes à 12 ou 16 voix se choisissent à la compilation et demandent davantage de calcul.
- **EDIT → LAYER** superpose deux sons en LAYER, partage le clavier en SPLIT ou affecte les deux parties à deux canaux MIDI en MULTI. Les réglages incluent le second son, le point de partage, le niveau, l’octave, le panoramique et le filtre.
- **SEL** règle la tonique, la gamme, la transposition et le jeu en accords. Les accords disponibles comprennent triade, septième, neuvième, sus4 et power chord. STRUM décale les départs des notes.
- **GLO → GLOBAL** regroupe tempo, swing, métronome CLICK et accord fin. **TUNING** règle la fondamentale et le diapason de 400 à 480 Hz. Les tempéraments incluent égal, juste, pythagoricien, mésotonique, Werckmeister III et Kirnberger III, ainsi que Rast, Bayati, slendro, pelog et les divisions de l’octave en 19, 24 ou 31 intervalles égaux. L’éditeur importe les gammes Scala `.scl`.

## Les 23 moteurs

Parcours les familles avec **ALGORITHM** ou filtre la banque par moteur dans **SAVE → PRESETS** avec K2. Les pages **EDIT 1 / 2** s’adaptent au moteur.

| Moteur | Possibilités |
| --- | --- |
| HYBRID | Trois oscillateurs, supersaw, FM, synchronisation, repliement d’onde, bruit, modulation en anneau et saturation. Deux filtres en série, en parallèle ou séparés, deux enveloppes, deux LFO, matrice interne de 16 routes et quatre macros |
| FMX | Six opérateurs, dix formes d’onde, modulation de phase, FM et modulation en anneau. Routage libre, 40 modèles, enveloppe de hauteur et pages OP, OP ENV, ROUTE et STORE |
| FM6 | Six opérateurs, 32 algorithmes et import de banques DX7 au format SysEx |
| DIGITAL | FM à quatre opérateurs et huit algorithmes pour pianos électriques, cloches et basses |
| WAVE | 16 tables de 16 formes chacune et quatre emplacements pour tables WAV utilisateur |
| WSEQ | 16 séquences synchronisées avec fondus entre formes d’onde, hauteurs et niveaux |
| VECTOR | Quatre ondes aux coins d’un plan, mélange X/Y et trajectoires automatiques |
| JUNO | DCO, dent de scie, impulsion à largeur variable, sous-oscillateur, bruit, passe-haut, filtre 24 dB et chorus stéréo I, II ou I+II |
| ANALOG | Deux oscillateurs analogiques virtuels, PWM, bruit, saturation et huit modèles de filtre |
| ACID | Basses avec filtre en échelle, accent et glissement entre notes |
| STRINGS | Registres 16, 8 et 4 pieds avec effet d’ensemble à trois lignes |
| MACRO | CHORD, SWARM, ADDITIVE et SPEECH avec porte passe-bas |
| PHASE | Distorsion de phase de type CZ |
| VPS | Déformation vectorielle de phase et balayages de formants |
| TERRAIN | Timbre obtenu en déplaçant une trajectoire sur huit surfaces |
| PHYS | Modélisation de cordes pincées ou sympathiques, barres, cloches et membranes |
| TRIO | Trois oscillateurs de style 8 bits, modulation en anneau, synchronisation et filtre multimode |
| LOFI | Impulsions, triangle, mémoire de formes d’onde et balayages de hauteur |
| WHEEL | Orgue à roues phoniques avec neuf tirettes |
| VOICE | Voyelles chantées par synthèse de formants |
| NOISE | Bruits du souffle au timbre métallique avec filtre résonant |
| GRAIN | Nuages de grains à partir des sources sonores intégrées |
| SAMPLE | Lecture instrumentale des quatre sources synthétisées en interne, chœur, verre, nappe et souffle |

## Modulation

- **ENV** dessine l’attaque, la décroissance, le maintien et le relâchement. ENV DEST agit sur filtre, hauteur et forme d’onde. ENV 2 dispose d’un mode boucle.
- **LFO** offre trois oscillateurs basse fréquence. Choisis sinus, triangle, dent de scie, carré ou échantillonnage aléatoire. Le premier propose phase et fondu. Les deux autres fonctionnent librement ou se relancent à chaque note.
- **LFO → MOD / MATRIX** associe une source à une destination avec une profondeur réglable sur 12 emplacements communs aux moteurs. Les sources comprennent les LFO, les enveloppes, la vélocité, la note, la molette, la pression, l’expression, le hasard, le glissé MPE, les quatre macros et les quatre pistes de modulation.
- **EDIT → MACROS** regroupe quatre commandes également pilotables par MIDI. **MOD SEQ** programme quatre pistes de valeurs pas à pas avec remplissage, cadence, longueur, lissage et redéclenchement. Elles font évoluer les paramètres indépendamment des notes.

## Effets et filtres

| Page | Réglages |
| --- | --- |
| FX | Distorsion et envois vers chorus, délai et réverbération |
| FX → FILTER | K1 LP, K2 HP et K3 MODL sur le son avant les effets. ANALOG, WAVE et VECTOR proposent SVF, Moog, MS-20, diode, SEM, coupe-bande, passe-bande et passe-haut |
| INSERT / INSERT 2 | Traitement par son, paramètres et mélange sec/traité. SOFT, HARD, FOLD, FUZZ, CRUSH, PHASER, FLANGER, CHORUS et variantes JUNO |
| DLY / DLY 2 | Délai synchronisé, réinjection, couleur, dosage et modes MONO, PING-PONG ou TAPE |
| REVERB | ROOM, PLATE, HALL et SHIMMER à l’octave supérieure |
| CHORUS | Modulation stéréo avec vitesse et profondeur réglables |
| EQ+COMP | Égaliseur trois bandes et compression du bus. Un limiteur à anticipation protège la sortie |
| GLO → MASTER | K1 DUST, K2 LP et K3 HP sur le mix du synthé |

**LP et HP sont liés à l’intérieur de chaque page.** LP part du bas à 0 % et HP du haut à 100 %. Si une limite franchit l’autre, elle l’entraîne. Par exemple, avec HP à 60 %, monter LP à 70 % déplace aussi HP à 70 %. SHIFT + rotation réinitialise le côté choisi. À 0 % LP et 100 % HP, les deux sont désactivés. MASTER et FX → FILTER gardent chacun leurs propres valeurs.

## Arpégiateur

**ARP** règle le mode, la cadence, les octaves et la durée des notes. **ARP 2** ajoute swing, probabilité, maintien et ordre. Avec le mode OFF et HOLD activé, un accord reste audible jusqu’au suivant.

Les 15 modes sont UP, DN, UPDN, RND, ORD, REPEAT, DNUP, UP+8, CONV, DIVG, PINKY, THUMB, WALK, CHORD et TURNG. Ce dernier construit une boucle évolutive à partir des notes tenues, avec mutation, graine et longueur de boucle.

**SPICE** dose les variations de silence, d’octave, de vélocité et de durée sur l’arpège et les pas. **DICE** renouvelle la variation. Maintiens ARP et une touche pendant la lecture pour répéter la note sur la grille. K1 choisit la cadence. En enregistrement, les répétitions sont inscrites dans le motif.

## Séquenceur

![Écriture dans le motif A](docs/noclip/notes-edit.png) ![Alternance automatique des motifs](docs/noclip/pattern-auto.png)

Appuie sur **SEQ** puis tourne **SELECT** pour passer de **NOTES** à **PATTERN**. Un nouvel appui sur SEQ passe aussi d’une page à l’autre.

### Jouer et écrire

Par défaut, le clavier et le MIDI permettent de jouer sans modifier le motif quand REC est désactivé. Appuie brièvement sur **EDIT** depuis l’une des deux pages pour ouvrir **NOTES** en écriture. L’écran affiche **EDIT**. Joue une note ou un accord pour remplacer le contenu du pas sélectionné. Relâche les touches pour avancer. **HOME maintenu → SEQ → STEP ADVANCE** permet de désactiver cette avance.

Un deuxième appui sur **EDIT** ou un changement de page ferme l’écriture. Pour effacer une note, maintiens **OCT+**, choisis **DELETE** avec K1, puis appuie sur **OCT+**.

| NOTES | Fonction |
| --- | --- |
| PRESETS | Zoom de 8, 16, 32 ou 64 pas |
| K1 | Parcourir les notes, y compris les voix d’un accord |
| K2 en édition | Modifier la hauteur |
| K3 en édition | Modifier la durée |
| K4 en édition | Déplacer une note ou un accord |
| OCT+ maintenu en édition | Ouvrir la fiche SLIDE, NUDGE, FILL, MOVE, COPY, DELETE. K1 choisit la ligne, K2 règle la valeur, OCT+ exécute et OCT− ferme |
| EDIT + OCT− / OCT+ | Annuler / rétablir |

### Deux motifs A et B

**PATTERN** conserve les réglages de longueur, division, swing et durée des notes. Le premier accès à B ou au mode AUTO crée B en copiant A. Les deux motifs partagent le son et le tempo.

| Sur PATTERN | Action |
| --- | --- |
| PRESETS gauche / droite | Choisir A / B en mode manuel |
| SHIFT + PRESETS droite | AUTO enchaîne A → B → A à la fin de chaque motif |
| SHIFT + PRESETS gauche | MAN répète le motif en cours |

À l’arrêt, le changement est immédiat. En lecture, **A>B** ou **B>A** indique un changement prévu à la fin de la boucle. Reviens au motif actif pour annuler. L’enregistrement suspend l’alternance. Pour modifier un motif précis, passe en MAN et sélectionne-le avant d’appuyer sur EDIT.

**Seul le motif actif est sauvegardé.** Il revient en A au chargement. L’autre motif est temporaire et disparaît au changement de projet ou à l’extinction.

**REC** enregistre en direct indépendamment du mode EDIT. **Attention, maintenir REC jusqu’au bout efface le motif actif.** Maintenir SEQ laisse le clavier jouable.

### Punch-in FX

Un appui bref sur **FX** ouvre les pages d’effets habituelles. Maintiens **FX** et joue sur les neuf touches noires intérieures pour transformer le son du synthé en direct. Les touches blanches restent jouables et les deux touches SHIFT conservent leurs fonctions.

![Écran PUNCH avec Reverse actif](docs/noclip/punch.png)

| Touches physiques de gauche à droite | Effets dans le même ordre |
|---|---|
| Sol♯3 · La♯3 · Do♯4 | Répétition 1/8 · Répétition 1/16 · Stutter accéléré |
| Ré♯4 · Fa♯4 · Sol♯4 | Reverse · Tape Stop · Half Speed |
| La♯4 · Do♯5 · Ré♯5 | Crush · Gate · Wobble |

Pour essayer **Stutter**, maintiens FX et Do♯4 puis joue une note blanche. Les répétitions accélèrent par paliers. Pour **Crush**, maintiens FX et La♯4 pendant une note et tourne K3 pour doser la réduction de résolution.

La dernière touche noire pressée prend la main. Relâche cette touche ou **FX** pour revenir au son direct. Les LED indiquent les touches disponibles et la touche active. Les gestes d’effet ne sont pas enregistrés dans le motif.

Pendant le maintien de **FX**, **K1** filtre le son de l’effet (passe-bas à gauche, passe-haut à droite), **K2** règle la vitesse (×0,5 à ×4), **K3** l’intensité et **K4** le mélange entre son direct et effet. Les réglages sont communs aux neuf effets et restent en mémoire jusqu’au redémarrage.

Les boucles utilisent une mémoire mono de 0,74 seconde à fréquence réduite. Si la durée demandée dépasse cette capacité, le firmware la divise par deux autant de fois que nécessaire pour rester dans le tempo.

## Audio USB et mixeur

![Mixeur à deux sources avec des niveaux d’exemple](docs/noclip/mixer.png)

1. Baisse MASTER, branche le câble USB de données et sélectionne **NOCLIP** dans les sorties audio de l’ordinateur. Lance une piste. Le volume et la sourdine de macOS agissent sur la source USB.
2. Appuie sur **SHIFT + GLO** puis relâche. Les voyants SHIFT et GLO restent allumés pour signaler le mixeur. Le clavier reste jouable.
3. Tourne **K3 → SRC** pour écouter **SYNTH** seul (par défaut), **USB** seul ou **BOTH** pour les mélanger. SHIFT + K3 rétablit SYNTH. Un curseur grisé indique que la source est coupée. Son niveau reste inchangé jusqu’à sa réactivation.
4. K1 règle **SYNTH** et K2 **USB**, de 0 à 100 %. À 100 %, le gain est unitaire. Pour faire ressortir la piste USB, baisse SYNTH. Remonte progressivement MASTER pour régler la sortie locale.
5. Appuie sur HOME ou SHIFT + GLO pour retrouver la page précédente, ou directement sur le bouton d’un autre menu. Les niveaux restent actifs jusqu’au redémarrage, qui les ramène à 100 % et sélectionne SYNTH.

![Indicateur temporaire de MASTER en mode BOTH](docs/noclip/mixer-master.png)

Quand tu tournes **MASTER**, une fine barre arrondie de trois pixels, sans poignée, apparaît au centre du bandeau sur HOME et dans les menus. Le bandeau habituel revient une seconde après le dernier mouvement.

La lecture USB stéréo PCM 16 bits à 44,1 ou 48 kHz rejoint la sortie locale après les effets du synthé. La capture USB prélève le synthé avant les deux niveaux du mixeur. L’ordinateur peut donc enregistrer le FM-1 sans réenregistrer son propre accompagnement.

Si la sortie manque, règle **HOME maintenu → AUDIO → USB SERIAL** sur OFF et redémarre le FM-1. Voir aussi les [détails techniques du flux USB](docs/usb-playback.md).

## MIDI

Les réglages MIDI se répartissent entre **GLO** et le menu **HOME maintenu → MIDI**. L’entrée accepte les notes et les commandes par USB ou TRS. Le port USB sert également à l’éditeur et aux mises à jour SysEx.

| Page | Fonctions |
| --- | --- |
| GLO → MIDI | IN CH sur OMNI ou 1 à 16, canal OUT, BEND automatique ou 1 à 24 demi-tons, LOCAL ON/OFF pour éviter les notes doublées par un logiciel |
| GLO → MIDI 2 | PROG autorise les changements de programme. SEND choisit les CC émis. EWI affecte le souffle CC 2 au volume seul ou au volume et à la pression |
| GLO → SYSTEM | Sortie des touches seules ou avec séquenceur et arpège, synchronisation interne, USB ou TRS, réception des notes et de l’horloge ou de l’horloge seule |
| HOME maintenu → MIDI | Envoi d’horloge USB et MPE sur les canaux membres 2 à 16 |

Le synthé reçoit pitch bend, molette, expression, sustain, pression de canal ou polyphonique, macros CC 16 à 19 et messages de mode de canal. Le programme 0 sélectionne le premier son d’usine. La position dans la banque complète vaut `128 × banque CC 0 + programme`, sons utilisateur après les sons d’usine.

### Piloter un logiciel avec les potentiomètres

Dans **GLO → MIDI 2 → SEND**, choisis **KNOB** pour MIDI Learn. Ce mode par défaut suit la commande physique d’une page à l’autre. **CC** reprend les numéros des paramètres compatibles de Clipper. **OFF** coupe l’envoi de ces commandes. La réception reste active.

| Commande | CC en mode KNOB |
| --- | --- |
| K1, K2, K3, K4 | 102, 103, 104, 105 |
| MASTER | 106 |
| SELECT avec ou sans SHIFT | 107 |
| PRESETS et ALGORITHM lors du choix des sons | 108 et 109 |

La valeur est ramenée sur 0 à 127. Par exemple, K1 à 75 % dans le mixeur envoie **CC 102, valeur 95**. Un changement de page peut produire un saut au mouvement suivant. Les colonnes vides et les actions sans valeur restent silencieuses.

SELECT envoie à chaque rotation, y compris sur HOME et dans le mixeur. Sa valeur de navigation débute à 64. SHIFT + SELECT sur HOME transmet le tempo ramené à la plage MIDI sans changer cette valeur de navigation.

## Personnalisation

### Écran et animations

Au démarrage, le logo NOCLIP devient net et les 27 touches s’allument des extrémités vers le centre. La forme d’onde apparaît à 1,4 s. Les touches inutiles s’éteignent progressivement selon le mode choisi. HOME prend le relais à 2,4 s. Une touche passe cette intro silencieuse.

Sur fond noir, les colonnes menthe, abricot, corail et cyan correspondent à K1, K2, K3 et K4. Le bandeau affiche le tempo sur HOME, une flèche quand SHIFT est actif et le titre centré dans les menus. Le numéro de page se lit en bas à droite. La zone inférieure conserve les pas et notes jouées, y compris dans le mixeur. Après un mouvement, elle indique brièvement le potentiomètre et le nom du réglage, sans numéro de CC.

Les curseurs bipolaires partent de zéro au centre, y compris dans le bandeau. Les poignées colorées au repos deviennent blanches pendant le réglage. Les graduations à gauche, le défilement des listes et l’animation des chiffres sont visuels et ne changent pas le pas du potentiomètre. Les choix ON/OFF utilisent les mêmes listes à sélection arrondie que les autres options. Les doubles chevrons animés GO indiquent une action.

![Page DISPLAY du menu HOME](docs/noclip/display.png)

Dans **HOME maintenu → DISPLAY** (7/7), K1 règle **ROLL** pour afficher les chiffres immédiatement ou les faire défiler comme un compteur. K2 règle **EASE** pour les listes et curseurs, de OFF à SLOW, NORM ou FAST. Les valeurs initiales sont ROLL ON et EASE NORM.

### Menu HOME

Maintiens HOME, tourne SELECT pour changer de section et utilise K1 à K4 sous les colonnes. Un appui bref sur HOME ferme le menu, même depuis ABOUT. Les touches d’octave ne changent pas de section. Les réglages sont enregistrés à l’arrêt de la lecture.

| Section | Options |
| --- | --- |
| SCREEN | Accent, zoom et accélération des potentiomètres. K1 choisit GREEN, GOLD, CORAL, CYAN, LILAC, PINK ou WHITE pour la courbe HOME et les repères du séquenceur. Le texte et les couleurs des potentiomètres restent fixes |
| LIGHTS | Intensité OFF, LOW, MID ou HIGH. Éclairage du clavier éteint, Do seuls, touches blanches ou toutes les touches. Éclairage des notes jouées |
| AUDIO | Coupe-bas du haut-parleur, audio USB MASTER ou FULL, liaison série USB, fréquence AUTO, 44,1 ou 48 kHz |
| SEQ | Avance automatique après saisie d’un pas |
| MIDI | Horloge USB sortante et plage de pitch bend MPE |
| SYS | Second cœur, calibrage matériel et version du firmware |
| DISPLAY | Défilement des chiffres (ROLL) et vitesse des curseurs et listes (EASE) |

Dans SYS, tourne K3 à droite pour lire **ABOUT** et utilise SELECT pour revenir. K2 lance le calibrage après deux rotations à droite. Une rotation à gauche annule avant confirmation. Pour surveiller la charge et les retards audio, consulte CPU, LATE et PEAK dans **GLO → SYSTEM**.

## Sons, projets et éditeur

- **SAVE → PRESETS** parcourt les sons d’usine, les sons utilisateur et les favoris. K2 filtre par moteur ou par banque USER.
- **EDIT → MORPH** crée deux états A et B et permet de passer progressivement de l’un à l’autre. RANDOM fait varier une section avec une intensité réglable. UNDO parcourt l’historique du son et COMPARE permet d’écouter les différences.
- **SAVE → USER** conserve un son dans un emplacement utilisateur. **PROJECT** gère les projets. La sauvegarde automatique reprend le travail courant après extinction. Pour conserver plusieurs versions, utilise des emplacements distincts.
- **SAVE → TOOLS** regroupe l’effacement du motif, la réinitialisation du son et la création d’un projet. Sauvegarde le travail à conserver avant de les utiliser.

### Utiliser l’éditeur web

Ouvre [l’éditeur local](http://127.0.0.1:8767/webapp/editor/) dans Chrome ou Edge avec le serveur en marche. Branche le FM-1 en USB, clique sur **Connect** et autorise MIDI SysEx. Pour explorer l’interface sans matériel, lance [Explore demo](http://127.0.0.1:8767/webapp/editor/?mock=1&auto=1#sound). Les réglages de la démo restent dans le simulateur.

- **Sound** regroupe les pages ENV, LFO, EDIT, FX, SEL et ARP. Choisis une famille, puis utilise les flèches ou la liste centrale pour changer de page. Chaque famille garde sa dernière page pendant la session.
- Les couleurs **K1 à K4** suivent celles du FM-1. Fais glisser un curseur ou sa valeur. Double-clique sur un curseur pour rétablir sa valeur par défaut.
- **Sequencer** affiche le motif et les vélocités. Déplie les outils sous la grille pour transformer la séquence, générer des motifs ou ouvrir leur bibliothèque.
- **Global** regroupe les réglages généraux et l’accordage. **Backup** permet de sauvegarder et restaurer l’appareil.
- **Download offline editor** enregistre un fichier HTML autonome qui contient les polices Inter et DM Mono ainsi que les icônes.

L’éditeur permet de modifier les paramètres en direct, d’éditer les sons HYBRID et FMX en détail, de tracer les pistes MOD SEQ et de travailler les motifs avec générateurs, outils de sélection et lignes de vélocité.

Il propose aussi les bibliothèques de sons et de motifs, l’annulation, la comparaison A/B, la génération aléatoire, l’import de banques DX7 `.syx`, de tables d’ondes WAV et de gammes Scala `.scl`, ainsi que la sauvegarde et la restauration complètes du FM-1.

## Publication

NOCLIP dérive de [Clipper](https://github.com/isod89/clipper-fm1), SLOOP et Felucca. Son identifiant USB et de paquet reste `FM-1_0000`. Le mode de secours conserve `FM-1_000`.

1. Dans **Settings → Pages**, sélectionner **GitHub Actions**. Si les déploiements de l’environnement `github-pages` sont restreints, autoriser les tags de version `v*`.
2. Pour une nouvelle version, modifier `VERSION` au format X.Y.Z puis lancer `python3 tools/sync_version.py`. Vérifier les changements et les enregistrer dans Git avec le firmware.
3. Sauvegarder les données, tester le paquet sur un FM-1 depuis V15 et depuis un autre firmware, vérifier son identité USB et tester le retour au firmware précédent.
4. Sur le commit validé, lancer `git tag "v$(cat VERSION)"` puis `git push origin "v$(cat VERSION)"`. Le workflow vérifie les versions, compile, teste, publie le paquet dans GitHub Releases et déploie le site. Comparer le paquet publié au paquet testé avant de confirmer l’essai sur le Hub.
5. Pour la première publication, vérifier la disponibilité de l’identifiant et les crédits des sons dans `fmhub.json`, puis [soumettre le dépôt public](https://thefirmwarehub.com/submit/) et confirmer par e-mail. Le Hub suit ensuite les releases du dépôt.
