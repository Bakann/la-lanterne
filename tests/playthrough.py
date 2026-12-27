#!/usr/bin/env python3
"""Joue la partie du début à la fin dans PyBoy et vérifie chaque étape.
pip install pyboy pillow ; captures dans build/shots/"""
import re, sys
from pathlib import Path
from pyboy import PyBoy

R = Path(__file__).resolve().parent.parent
SHOTS = R / "build/shots"; SHOTS.mkdir(parents=True, exist_ok=True)
SYM = {m[2]: int(m[1], 16) for m in re.finditer(r"^\w\w:(\w{4}) _(\w+)$", (R / "build/la-lanterne.sym").read_text(), re.M)}
gb = PyBoy(str(R / "build/la-lanterne.gb"), window="null", sound_emulated=False)
gb.set_emulation_speed(0)
v = lambda n: gb.memory[SYM[n]]
shot = lambda n: gb.screen.image.convert("RGB").save(SHOTS / f"{n}.png")


def check(cond, what):
    print(("ok   " if cond else "ÉCHEC ") + what)
    if not cond:
        shot("echec"); print({k: v(k) for k in ("room", "px", "py", "dir", "flies", "talking")}); sys.exit(1)


def tap(k, wait=12):
    gb.button_press(k); gb.tick(4); gb.button_release(k); gb.tick(wait)


def finish(name=None):
    """Lit un dialogue jusqu'au bout."""
    gb.tick(150)
    if name: shot(name)
    for _ in range(60):
        if not v("talking"): 
            gb.tick(12)
            if not v("talking"): return
        tap("a", 60)
    check(False, "dialogue qui ne se ferme pas")


def go(axis, target, room=None, limit=500):
    """Marche sur un axe jusqu'à la position, ou jusqu'au changement de salle."""
    start = v("room")
    for _ in range(limit):
        if room is not None and v("room") == room: break
        if room is None and abs(v("p" + axis) - target) <= 1: break
        if v("talking"): finish()
        k = {("x", 0): "left", ("x", 1): "right", ("y", 0): "up", ("y", 1): "down"}[axis, int(target > v("p" + axis))]
        gb.button_press(k); gb.tick(1); gb.button_release(k)
    gb.tick(40)
    check(v("room") == room if room is not None else abs(v("p" + axis) - target) <= 3, f"marche {axis} -> {target}" + (f", salle {room}" if room is not None else ""))


def face(k): gb.button_press(k); gb.tick(3); gb.button_release(k); gb.tick(4)


gb.tick(150); shot("1-titre")
tap("start", 90); check(v("talking") == 1, "l'intro s'ouvre"); finish("2-intro")
# luciole libre : attendre qu'elle passe sur Lucie
go("y", 96)
for _ in range(60):
    if v("wild_done"): break
    gb.tick(20)
check(v("wild_done") == 1, "luciole du jardin"); finish("3-luciole"); check(v("flies") == 1, "1 luciole")
go("y", 62)
go("x", 255, room=1); shot("4-plage")
# buisson
go("x", 18); go("y", 80); face("down"); tap("a"); finish("5-buisson"); finish()
check(v("flies") == 2, "2 lucioles")
# seau
go("y", 62); go("x", 72); go("y", 109); go("x", 80); face("right"); tap("a"); finish("6-seau"); check(v("has_fish") == 1, "poisson pris")
go("x", 72); go("y", 62); go("x", 88); go("y", 0, room=2); shot("7-phare")
# lanterne trop tôt
go("y", 100); go("x", 66); go("y", 58); face("up"); tap("a"); finish("8-lanterne"); check(v("lit") == 0, "la lanterne refuse de s'allumer à 2 lucioles")
# chat
go("y", 66); go("x", 94); face("right"); tap("a"); finish("9-chat"); finish(); check(v("flies") == 3, "3 lucioles")
go("x", 66); go("y", 58); face("up"); tap("a"); finish(); gb.tick(260); check(v("lit") == 1, "phare allumé"); check(v("room") == 1, "fin sur la plage")
finish("10-fin"); shot("11-jour")
go("x", 0, room=0); go("x", 100); go("y", 56); face("up"); tap("a"); finish("12-basile")
print("Partie terminée de bout en bout.")
gb.stop(save=False)
