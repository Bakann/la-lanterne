
import re
from pyboy import PyBoy
gb = PyBoy("jeu/jeu.gb", window="null", sound_emulated=False)
gb.set_emulation_speed(0)
gb.tick(150)  # démarrage de la console
SYM = {m[2]: int(m[1], 16) for m in re.finditer(r"^\w\w:(\w{4}) _(\w+)$", open("jeu/jeu.sym").read(), re.M)}
def lire(nom): return gb.memory[SYM[nom]]
def attendre(images): gb.tick(images)
def appuyer(touche, images=6):
    gb.button_press(touche); gb.tick(images); gb.button_release(touche); gb.tick(6)
def photo(nom): gb.screen.image.convert("RGB").resize((320, 288), 0).save("jeu/" + nom + ".png")

NOMS = {"u": "up", "d": "down", "l": "left", "r": "right"}
SOLUTIONS = [
    "rr",
    "rrrrdld",
    "ddldrrrrulluurrurdd",
    "udlrrr",
    "rrrrllllddrrrlldrrrdrululur",
    "luddurrrudd",
]

def bouger(chemin):
    for c in chemin:
        appuyer(NOMS[c], 4)
        attendre(4)

attendre(20)
assert lire("etat_jeu") == 0, "le jeu doit demarrer sur le titre"
photo("1-titre")
appuyer("start", 4)
attendre(10)
assert lire("etat_jeu") == 1, "Start doit lancer le jeu"

# Annuler (A) et recommencer (B)
x = lire("joueur_x")
bouger("d")
bouger("l")
assert lire("joueur_x") == x - 1, "le joueur doit bouger"
appuyer("a", 4)
attendre(4)
assert lire("joueur_x") == x, "A doit annuler le dernier pas"
appuyer("b", 4)
attendre(10)
assert lire("pas") == 0, "B doit recommencer la salle"

for n, chemin in enumerate(SOLUTIONS):
    assert lire("niveau") == n, "mauvais niveau, attendu %d" % (n + 1)
    photo("%d-salle%d" % (n + 2, n + 1))
    bouger(chemin)
    assert lire("etat_jeu") == 2, "salle %d non terminee" % (n + 1)
    attendre(50)
    print("salle", n + 1, "ok")

assert lire("etat_jeu") == 3, "ecran de victoire attendu"
photo("8-victoire")
appuyer("start", 4)
attendre(10)
assert lire("etat_jeu") == 0, "Start doit revenir au titre"

print("TEST RÉUSSI")
