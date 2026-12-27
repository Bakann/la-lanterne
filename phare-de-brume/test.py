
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

NOMS = {'u': 'up', 'd': 'down', 'l': 'left', 'r': 'right'}
SOL = ["ddrdrrddrrrrddrrrrrrddddrrdr", "ddddddrrdrrrrrrrrrrrrrrddddddr", "rrrrrrrrrrrrrrrrdddddddddddddr", "dddddddddddddrrrrrrrrrrrrrrrrr", "rrrrrrrrrrrrrrrrrdddddddddddddlllllllllllllllll"]
attendre(30)
assert lire("game_state") == 0, "doit demarrer sur le titre"
photo("1-titre")
appuyer("start", 20)
attendre(20)
assert lire("game_state") == 1, "START doit lancer le jeu"
# A recommence le niveau sans gagner de points
for k in SOL[0][:SOL[0].rfind("r")]:
    appuyer(NOMS[k], 4)
assert lire("score") == 20, "le relais doit rapporter 20"
appuyer("a", 4)
attendre(20)
assert lire("score") == 0 and lire("moves") == 0, "A doit remettre le niveau a zero"
for n, chemin in enumerate(SOL):
    assert lire("level") == n, "niveau %d attendu" % (n + 1)
    photo("%d-niveau%d" % (n + 2, n + 1))
    for k in chemin:
        appuyer(NOMS[k], 4)
    attendre(20)
    print("niveau", n + 1, "ok")
assert lire("game_state") == 2, "ecran de fin attendu"
assert lire("score") == 250, "score final attendu : 250"
photo("7-fin")
appuyer("start", 20)
assert lire("game_state") == 0, "START doit revenir au titre"

print("TEST RÉUSSI")
