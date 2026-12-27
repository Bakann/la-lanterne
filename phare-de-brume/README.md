# Phare de Brume

Un jeu de labyrinthe pour Game Boy : activer le relais, ce qui ouvre les portes, puis rejoindre le phare. Cinq niveaux.

**[Jouer en ligne](https://bakann.github.io/la-lanterne/phare-de-brume/)** · ROM : `docs/phare-de-brume/phare-de-brume.gb`

Commandes : croix pour bouger, A pour recommencer le niveau, Start pour commencer.

Le jeu a été écrit par Gemini, puis corrigé, testé et compilé par Claude :

- une boucle sans fin figeait le jeu au lancement (un compteur limité à 255 devait atteindre 300) ;
- les niveaux avaient 16 lignes, mais le code n'en prévoyait que 15 ;
- une partie de l'alphabet n'était pas chargée ;
- le score dépassait 255 et repartait de zéro ;
- les portes pouvaient être contournées : elles ferment maintenant l'accès au phare.

Recompiler : ouvrir [l'atelier Colab](../fanal/atelier-gameboy.ipynb), coller `etape-1.txt` dans l'étape 1, puis lancer les deux étapes.

La page utilise l'émulateur [binjgb](https://github.com/binji/binjgb), licence MIT (texte dans `docs/vendor/LICENSE-binjgb`).
