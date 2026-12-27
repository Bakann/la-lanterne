#!/usr/bin/env python3
"""Vérifie saut d'orbite, points doublés, pause, défaite, reprise et retour au titre."""
import re
from pathlib import Path
from pyboy import PyBoy
R=Path(__file__).resolve().parent;(R/"build/shots").mkdir(exist_ok=True)
SYM={m[2]:int(m[1],16) for m in re.finditer(r"^\w\w:(\w{4}) _(\w+)$",(R/"build/perihelie.sym").read_text(),re.M)}
g=PyBoy(str(R/"build/perihelie.gb"),window="null",sound_emulated=False);g.set_emulation_speed(0)
v=lambda n,i=0:g.memory[SYM[n]+i]
def met(n,x,i=0):g.memory[SYM[n]+i]=x
def tap(k,t=4,w=10):g.button_press(k);g.tick(t);g.button_release(k);g.tick(w)
def shot(n):g.tick(1);g.screen.image.save(R/f"build/shots/{n}.png")
g.tick(200);assert v("etat")==0;tap("start",4,20);assert v("etat")==1;shot("t-aide")
g.tick(100);assert v("etat")==2
tap("b",4,30);assert v("pr")==36,"B doit rapprocher";shot("t-orbite-proche")
for i in range(6):met("et",0,i)
met("ea",v("pa"));met("er",20);met("eh",1);met("et",1);s=v("score");tap("a",2,14);assert v("score")==s+2,"points doublés près de l'étoile"
tap("b",4,30);assert v("pr")==60,"B doit éloigner"
tap("start");assert v("pause_on")==1;shot("t-pause");a=v("restants");g.tick(120);assert v("restants")==a
tap("start");assert v("pause_on")==0
# les touches vont du côté indiqué, en bas comme en haut
for p,k,signe in((32,"right",-1),(96,"right",1),(0,"down",1),(64,"down",-1)):
    met("inv",200);met("pa",p);g.tick(2);tap(k,12,2);d=(v("pa")-p+64)%128-64;assert d*signe>3,(p,k,d)
met("secteur",2);met("vies",1);met("inv",0)
for i in range(6):met("br",0,i)
met("ba",v("pa"));met("br",56);g.tick(12);assert v("etat")==5,"défaite";g.tick(80);shot("t-perdu")
tap("a",4,20);assert v("etat")==1 and v("secteur")==2 and v("vies")==3 and v("score")==0,"reprise"
met("vies",1);g.tick(110);met("inv",0);met("ba",v("pa"));met("br",56);g.tick(100);tap("start",4,20);assert v("etat")==0,"retour au titre";shot("t-titre2")
print("TEST RÉUSSI")
