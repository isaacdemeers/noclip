# NOCLIP 1.0.0 · M-VAVE FM-1

NOCLIP transforme le FM-1 en synthétiseur polyphonique à **23 moteurs**. Choisis un son parmi plus de 400 presets, joue un accord, enregistre une boucle et accompagne une piste envoyée par ton ordinateur en USB. Le mixeur du FM-1 permet de doser les deux sources au casque.

![Simulation du démarrage de NOCLIP et de l’éclairage du clavier](docs/noclip/intro.gif)

[Guide des fonctionnalités](features.md) · [Installer sur Mac](#installer-sur-mac) · [Origines et licences](#origines-et-licences)

## Premier essai

1. Sur **HOME**, tourne **ALGORITHM** pour changer de famille et **PRESETS** pour choisir un son. Les quatre potentiomètres K1 à K4 suivent les colonnes de couleur à l’écran.
2. Appuie sur **FX**, puis tourne **SELECT** jusqu’à **REVERB**. Pour retrouver la valeur par défaut d’un paramètre, maintiens la première ou la dernière touche noire (**SHIFT**) et tourne son potentiomètre.
3. Pour garder cette page sous la main, maintiens **SHIFT** et une touche noire intérieure jusqu’à **SHORTCUT SAVED**. Reviens à HOME et refais la combinaison brièvement pour rappeler la page.
4. Appuie sur **SEQ** et joue quelques notes ou accords. Lance la lecture. Sur **HOME**, maintiens **SHIFT** et tourne **SELECT** pour régler le tempo.
5. Pour jouer sur une piste du Mac, choisis **NOCLIP** comme sortie audio dans macOS. Ouvre **SHIFT + GLO**, relâche les touches, puis règle le synthé avec K1 et l’USB avec K2.

Le [guide complet](features.md) détaille les moteurs, les effets, l’édition des notes, les commandes MIDI, les sauvegardes et les changements depuis Clipper.

## Installer sur Mac

**Sauvegarde tes sons et tes projets avant de flasher le FM-1.** Utilise un câble USB de données et une alimentation stable. Une mise à jour interrompue peut nécessiter un [FM-1 Transporter](https://github.com/kurogedelic/FM-1-transporter) pour récupérer l’appareil.

L’installateur public de Clipper distribue Clipper. Pour obtenir NOCLIP, génère l’installateur local à partir de ce dépôt.

### Préparer le projet

Installe Docker Desktop et Python 3. Suis la rubrique [Prerequisites (macOS)](OLD/noclip/BUILDING.md#prerequisites-macos) pour installer la chaîne JieLi et le SDK AC79. Puis, depuis la racine du dépôt dans le terminal de VS Code, prépare Python une première fois.

```sh
python3 -m venv .venv
.venv/bin/python -m pip install Pillow
```

### Compiler et ouvrir le site local

Lance Docker Desktop, attends que le moteur soit prêt puis exécute ces commandes dans le même dossier.

```sh
export PATH="$HOME/.docker/bin:$PWD/.venv/bin:$PATH"
sh build.sh &&
python3 web/make_site.py build/felucca.fwsc 1.0.0 build/noclip-site &&
python3 -m http.server 8767 --bind 127.0.0.1 --directory build/noclip-site
```

Le paquet obtenu se trouve dans `build/noclip-site/firmware/noclip-1.0.0.fwsc`. Si le site a déjà été généré pour cette version, la dernière commande suffit pour le relancer.

1. Laisse le terminal ouvert. Dans Chrome ou Edge, ouvre [l’installateur local](http://127.0.0.1:8767/webapp/installer/).
2. Branche le FM-1, autorise l’accès MIDI SysEx et vérifie que l’installateur propose **NOCLIP 1.0.0**. Clique sur **Installer** et garde le câble branché jusqu’au redémarrage.
3. Maintiens **HOME**, tourne **SELECT** jusqu’à **SYS**, puis K3 vers la droite. **ABOUT** indique la version installée.
4. Ouvre [l’éditeur local](http://127.0.0.1:8767/webapp/editor/) pour éditer et sauvegarder tes sons. Une fois terminé, arrête le serveur avec Ctrl+C.

## Origines et licences

NOCLIP dérive de [Clipper 1.3.1](https://github.com/isod89/clipper-fm1), issu de SLOOP et Felucca. Le [comparatif](features.md#de-clipper-à-noclip) distingue les fonctions héritées et les changements de NOCLIP.

Le code est sous [GPL-3.0-only](LICENSE). Consulte les [conditions et crédits d’origine](OLD/LICENSING.md) et les [licences des composants tiers](LICENSES/).

Le dossier [OLD](OLD/) conserve les documents et visuels historiques, dont les README de [SLOOP](OLD/docs/sloop/README-SLOOP.md), [Clipper](OLD/README.md) et [NOCLIP avant la réorganisation](OLD/noclip/README.md). Les instructions de ces archives correspondent à leurs versions respectives.
