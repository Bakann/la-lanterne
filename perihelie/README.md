# Périhélie

Un shoot em up circulaire pour Game Boy : on tourne autour d'une étoile, on tire vers le centre et on saute entre deux orbites. Quatre secteurs, quatre noyaux.

**[Jouer en ligne](https://bakann.github.io/la-lanterne/perihelie/)** · ROM : `docs/perihelie/perihelie.gb`

- **Croix** : le vaisseau part du côté indiqué et continue de tourner tant qu'on appuie
- **A** maintenu : tir continu
- **B** : changer d'orbite. Près de l'étoile, les points sont doublés, mais on a moins de temps pour réagir
- **Start** : pause

Le jeu s'inspire du principe de [WYRMHOLE](https://github.com/QuinnPainter/Wyrmhole), de Quinn Painter : tourner au bord et tirer vers le centre. Le code, les dessins et la musique ont été écrits de zéro par Claude, sans reprendre de fichier de ce projet.

## Fichiers

| Fichier | Contenu |
|---|---|
| `main.c` | Le jeu |
| `sprites.txt`, `music.txt`, `textes.txt` | Ennemis, musiques et textes, modifiables à la main |
| `gen.py` | Vaisseau, fond et tables de calcul, convertis en C |
| `test.py` | Vérifie les commandes, la pause, la défaite et la reprise |
| `bot.py` | Un robot qui joue une partie entière sans tricher |
| `web.py` | Construit la page web |

Compiler, depuis ce dossier : `bash mk.sh` (attend GBDK-2020 dans `../../tools/gbdk`), puis `python3 web.py`.
