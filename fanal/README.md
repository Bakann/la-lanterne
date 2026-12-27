# Fanal

Un jeu de réflexion pour Game Boy : pousser les lanternes sur les socles pour allumer le phare, en six salles.

**[Jouer en ligne](https://bakann.github.io/la-lanterne/fanal/)** · ROM : `docs/fanal/fanal.gb`

Le jeu a été écrit par Gemini. Claude a complété le test, corrigé la position d'une flamme sur l'écran de fin, puis compilé la ROM et la page web.

- Commandes : croix pour bouger, A pour annuler le dernier coup, B pour recommencer la salle, Start pour commencer.
- Recompiler : ouvrir `atelier-gameboy.ipynb` dans Google Colab, coller `etape-1.txt` dans l'étape 1, puis lancer les deux étapes.
- `main.c` est le code du jeu, `test.py` joue la partie du début à la fin.

La page utilise l'émulateur [binjgb](https://github.com/binji/binjgb), licence MIT (texte dans `docs/vendor/LICENSE-binjgb`).
