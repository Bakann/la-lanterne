# Comment La Lanterne a été fabriquée

Ce guide explique le jeu de A à Z, sans supposer que tu sais programmer. À la fin, tu pourras le modifier toi-même.

[Joue d'abord une partie](https://bakann.github.io/la-lanterne/), ça prend quelques minutes et le reste sera plus clair.

## 1. L'idée : faire un jeu pour une très petite machine

La Game Boy est sortie en 1989. Voici ce qu'elle offre :

| | Game Boy |
|---|---|
| Écran | 160 x 144 pixels |
| Couleurs | 4 nuances |
| Mémoire de travail | 8 Ko, soit environ 8 000 lettres |
| Taille de notre jeu | 32 Ko, moins qu'une photo de téléphone |

Ces limites aident : on ne peut pas tout faire, alors on choisit. Ici, trois lieux, une mission et une fin.

Le jeu a été écrit pendant une conversation avec Claude, une IA. Une personne a donné l'envie et les décisions, l'IA a écrit le code, les dessins, la musique et les tests.

## 2. Le trajet, du texte au jeu

```mermaid
flowchart LR
  A[Fichiers texte<br>dessins, salles, dialogues, notes] -->|script Python| B[Tableaux de nombres]
  C[Règles du jeu<br>en langage C] --> D[Compilateur GBDK]
  B --> D
  D --> E[ROM .gb<br>la cartouche]
  E --> F[Émulateur<br>dans la page web]
```

- Le **compilateur** traduit le code écrit par un humain (ou une IA) en instructions que la console comprend.
- La **ROM** est le contenu de la cartouche, dans un seul fichier.
- L'**émulateur** est un programme qui imite une Game Boy. Grâce à lui, ton navigateur peut lire la ROM.

## 3. Les dessins sont du texte

Ouvre `assets/sprites.txt`. Voici le chat :

```text
  #    #        
  ##  ##        
  #oooo#        
 #oooooo#       
 #.oo.oo#   ##  
 #oo##oo#  #oo# 
 #oooooo#####oo#
  #oooooooooo#o#
```

Chaque caractère est un pixel : `#` pour noir, `o` pour foncé, `.` pour clair. L'espace est transparent pour les personnages et blanc pour le décor.

**Pourquoi des carreaux ?** La console n'a pas assez de mémoire pour retenir chaque pixel de l'écran. Elle retient donc des petits carreaux de 8 x 8 pixels, les *tuiles*, et les répète, comme du carrelage. L'écran compte 360 cases, mais on n'a droit qu'à 256 tuiles de décor différentes. Le jeu en utilise 245, lettres comprises : c'est pour ça que tous les arbres se ressemblent.

Les personnages sont des *sprites* : des images posées par-dessus le décor, qui peuvent bouger librement.

**L'astuce du miroir :** Lucie n'est dessinée que tournée vers la droite. Quand elle va à gauche, la console retourne l'image. Un dessin économisé !

## 4. Les salles sont des grilles de lettres

Dans `assets/maps.txt`, une lettre vaut une case de 16 x 16 pixels :

```text
TTTTTTTTTT     T = arbre
Tg,ggfg,gT     g = herbe, f = fleur
Tppppppppp     p = chemin
```

*(extrait simplifié)*

Certaines cases sont marquées « solides ». Avant chaque pas, le jeu regarde la case devant les pieds de Lucie. Si elle est solide, Lucie ne bouge pas. Un mur dans un jeu vidéo, c'est juste une question posée avant d'avancer.

## 5. Le cœur du jeu : une boucle

Environ 60 fois par seconde, le jeu refait la même chose (à la fin de `src/main.c`) :

1. attendre que l'écran soit prêt ;
2. regarder quels boutons sont appuyés ;
3. déplacer Lucie et la luciole ;
4. vérifier s'il se passe quelque chose ;
5. redessiner les personnages.

C'est si rapide que ton œil voit un mouvement continu. Presque tous les jeux vidéo fonctionnent ainsi.

## 6. Comment le jeu se souvient de ce que tu as fait

Avec des *variables*, des petites boîtes qui contiennent un nombre :

- `flies` : combien de lucioles tu as trouvées ;
- `has_fish` : 1 si tu as le poisson, 0 sinon ;
- `lit` : 1 si le phare est allumé.

Quand tu parles au chat, le jeu se demande :

> A-t-il déjà mangé ? Alors il ronronne.
> Sinon, as-tu le poisson ? Alors il te laisse la luciole.
> Sinon, il a l'air d'avoir faim.

Une énigme, c'est une suite de « si… alors… sinon ».

## 7. La nuit et le jour sans redessiner

Les dessins sont les mêmes la nuit et le jour. Seule la *palette* change, c'est-à-dire la règle qui dit quelle nuance afficher.

| Dans le dessin | Le jour | La nuit |
|---|---|---|
| blanc | blanc | clair |
| clair | clair | foncé |
| foncé | foncé | noir |
| noir | noir | noir |

La nuit, le décor s'assombrit d'un cran. Quand la lanterne s'allume, on change **un seul nombre** et tout l'écran s'éclaire.

## 8. La musique

Dans `assets/music.txt`, les notes sont écrites avec leur nom anglais : `A4` est un la, `C5` un do. Un tiret prolonge la note, un point fait un silence.

La console ne lit pas d'enregistrement. Elle fabrique le son en direct, avec quatre petits générateurs : ici, un pour la mélodie, un pour la basse et deux pour les bruitages. À chaque note, le jeu envoie un nombre qui règle la hauteur du son.

## 9. Tester : un robot joue à notre place

Le fichier `tests/playthrough.py` joue toute la partie tout seul : il marche, attrape les lucioles, prend le poisson, parle au chat et allume le phare. À chaque étape, il vérifie que tout va bien.

Ça évite de tout rejouer à la main après chaque changement. Mais un robot ne sait pas si le jeu est amusant ou si la musique est belle : pour ça, il faut des humains.

### De vrais bugs rencontrés

- **La luciole s'enfuyait.** Son trajet suivait une horloge qui continuait de tourner pendant les dialogues, alors qu'elle, elle s'arrêtait. Elle se décalait donc peu à peu. Solution : lui donner sa propre horloge.
- **Un « ! » tout seul en début de ligne.** Le texte était coupé au mauvais endroit. Solution : coller la ponctuation au mot d'avant.
- **Les boutons ne faisaient rien sur la page web.** Le jeu tournait, mais la manette n'était pas « branchée » à l'émulateur. Il manquait une ligne.

Se tromper est normal. Programmer, c'est surtout chercher pourquoi ça ne marche pas.

## 10. La mise en ligne

Le dossier `docs/` contient la page web, l'émulateur et la ROM. **GitHub Pages**, un service de GitHub, l'affiche comme un site. Chaque fois que le dossier change, le site se met à jour.

## À toi de jouer

Du plus simple au plus difficile :

1. **Change un dialogue** dans `assets/dialogues.txt`. Le retour à la ligne est automatique.
2. **Ajoute des fleurs** : remplace des `g` par des `f` dans `assets/maps.txt`. Garde bien 10 lettres par ligne.
3. **Dessine un chapeau au chat** dans `assets/sprites.txt`. Garde 16 lignes de 16 caractères.
4. **Écris ta mélodie** dans `assets/music.txt`. Les deux lignes doivent avoir le même nombre de notes.
5. **Ajoute un personnage** : il faudra toucher à `src/main.c`.

Modifier le texte ne suffit pas : il faut ensuite recompiler, avec les instructions du [README](README.md#compiler). Si tu te trompes dans un dessin ou une salle, le script te dira où.

## Petit lexique

| Mot | Sens |
|---|---|
| Bug | Une erreur dans un programme |
| Compiler | Traduire le code en instructions pour la machine |
| Dépôt | Le dossier d'un projet sur GitHub, avec tout son historique |
| Émulateur | Un programme qui imite une autre machine |
| Palette | La liste des nuances affichées |
| ROM | Le contenu d'une cartouche de jeu |
| Sprite | Une image mobile posée sur le décor |
| Tuile | Un carreau de 8 x 8 pixels |
| Variable | Une boîte qui garde un nombre en mémoire |
