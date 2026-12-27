# La Lanterne

Un petit jeu d'exploration pour la Game Boy d'origine, entièrement développé dans une conversation avec Claude : code, dessins, musique, dialogues et tests.

![Écran titre, dialogue de nuit et fin de jour](docs/img/captures.png)

Le phare s'est éteint. Lucie doit trouver trois lucioles pour rallumer la lanterne. La partie dure quelques minutes.

**[Jouer en ligne](https://bakann.github.io/la-lanterne/)** · **[Comprendre comment le jeu est fait](COMMENT-CA-MARCHE.md)** (sans savoir programmer)

Un second jeu se trouve dans ce dépôt : **[Fanal](https://bakann.github.io/la-lanterne/fanal/)**, un jeu de réflexion ([détails](fanal/README.md)).

Et un troisième : **[Phare de Brume](https://bakann.github.io/la-lanterne/phare-de-brume/)**, un jeu de labyrinthe ([détails](phare-de-brume/README.md)).

Et un quatrième : **[Périhélie](https://bakann.github.io/la-lanterne/perihelie/)**, un shoot em up circulaire ([détails](perihelie/README.md)).

## Jouer

- **Dans un navigateur** : [bakann.github.io/la-lanterne](https://bakann.github.io/la-lanterne/), ou en local avec `python3 -m http.server -d docs`.
- **Dans un émulateur ou sur une console avec cartouche flash** : `docs/la-lanterne.gb`. La ROM a été testée en émulateur, pas sur une vraie console.

Commandes : croix pour marcher, A pour parler, fouiller et accélérer le texte, Start pour commencer. Au clavier : flèches, X ou Espace (A), W (B), Entrée (Start).

## Modifier le jeu

Tout le contenu est en texte, donc facile à changer depuis une conversation :

| Fichier | Contenu |
|---|---|
| `assets/dialogues.txt` | Les dialogues, mis en page automatiquement |
| `assets/maps.txt` | Les trois salles, une lettre par case |
| `assets/tiles.txt`, `sprites.txt`, `lighthouse.txt` | Les dessins, un caractère par pixel |
| `assets/music.txt` | Les deux musiques, note par note |
| `src/main.c` | Les règles du jeu |

## Compiler

Il faut Python 3, `make` et [GBDK-2020](https://github.com/gbdk-2020/gbdk-2020/releases) (version utilisée : 4.6.0).

```sh
make GBDK_HOME=/chemin/vers/gbdk        # ROM + version web
pip install pyboy pillow
make test GBDK_HOME=/chemin/vers/gbdk   # joue la partie du début à la fin
```

## Contraintes respectées

ROM de 32 Ko, écran de 160 x 144 en 4 nuances, 245 tuiles de décor sur 256, 32 tuiles de sprites. La nuit et le jour utilisent les mêmes dessins : seule la palette change.

## Composants tiers

- [binjgb](https://github.com/binji/binjgb), émulateur de Ben Smith, licence MIT (`docs/vendor/`)
- [font8x8](https://github.com/dhepper/font8x8), police de Daniel Hepper, domaine public (`vendor/font8x8/`)

Projet indépendant, sans lien avec Nintendo.
