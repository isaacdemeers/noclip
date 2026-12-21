# Lecture USB du FM-1

Le Mac envoie des trames stéréo PCM 16 bits à 44,1 ou 48 kHz. Le FM-1 les
mélange au synthé sur sa sortie locale. La capture USB reste celle du synthé
pour éviter de renvoyer le son de l’ordinateur vers sa propre entrée.

## Réutiliser les échantillons

- Dans `firmware/src/usb.c`, TIMER5 reçoit les paquets sur EP4 OUT.
  `play_packet(pcm, bytes)` copie les trames dans le tampon circulaire avant
  que le contrôleur USB réutilise la mémoire DMA. Garder la séquence
  FlushFIFO et la réactivation du mode isochrone validées sur le FM-1.
- Dans `firmware/src/audio.c`, `play_start()` ajuste le rééchantillonnage
  au début de chaque demi-tampon I²S. `audio_block()` appelle ensuite
  `play_read(usb_pcm, n)` une fois par bloc de n trames.
- Si la lecture réussit, `usb_pcm[2*i]` contient le canal gauche et
  `usb_pcm[2*i+1]` le droit, en Q15 signé sur 32 bits à la cadence du synthé.
  Les valeurs précèdent la sourdine, le niveau logiciel et le MASTER.
  Si la lecture renvoie zéro, le tampon conserve ses anciennes données.
  Ignorer ce bloc ou fournir du silence au traitement suivant.
- Pour un effet ou un enregistreur, partager ce même bloc avec le nouveau
  traitement. Un second appel à `play_read` consommerait les trames suivantes.
  Le tampon sera réécrit au bloc suivant. Pour conserver le son, le copier
  dans un tampon dédié sans bloquer l’interruption audio.

## Niveau d’écoute

Les niveaux SYNTH et USB sont définis dans [monitor.h](../firmware/src/monitor.h).
Chaque valeur de 0 à 100 est convertie en gain Q12, avec 4096 pour 100 %.
Le gain suit une rampe de 128 trames pour une variation de pleine échelle.
Les deux niveaux reviennent à 100 % au démarrage. K3 sélectionne SYNTH
(par défaut), USB ou BOTH. Pour une source inactive, `monitor_target` renvoie
zéro sans écraser le niveau. La lecture du tampon continue pendant la coupure.

Dans `audio.c`, la capture USB précède `monitor_synth` et `play_mix`.
Le premier atténue le synthé local. Le deuxième additionne le signal USB
en tenant compte du niveau USB, du volume du Mac, de la sourdine et de MASTER.
La somme est bornée à la plage 16 bits. Réduire les niveaux en cas d’écrêtage.

## Vérification

Depuis la racine du dépôt, après compilation, exécuter les tests USB
dans les trois configurations de console série.

```sh
for mode in 0 1 2; do
    cc -O2 -DT_CDC=$mode -DHALF_FRAMES=256 -Ifirmware/hal tests/uac_test.c -lm -o build/uac$mode &&
        build/uac$mode || exit 1
done
```
