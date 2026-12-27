#!/usr/bin/env python3
"""Un robot joue la partie dans PyBoy, sans tricher. Usage : bot.py [graine]"""
import re,sys,random,math
from pathlib import Path
from pyboy import PyBoy
R=Path(__file__).resolve().parent;S=R/"build/shots";S.mkdir(exist_ok=True)
SYM={m[2]:int(m[1],16) for m in re.finditer(r"^\w\w:(\w{4}) _(\w+)$",(R/"build/perihelie.sym").read_text(),re.M)}
seed=int(sys.argv[1]) if len(sys.argv)>1 else 1;random.seed(seed)
g=PyBoy(str(R/"build/perihelie.gb"),window="null",sound_emulated=False);g.set_emulation_speed(0)
v=lambda n,i=0:g.memory[SYM[n]+i]
sc=lambda n:v(n)+256*v(n,1)
shot=lambda n:g.screen.image.convert("RGB").save(S/f"{n}.png")
g.tick(150+seed*7);
if seed==1:shot("1-titre")
g.button_press("start");g.tick(4);g.button_release("start")
held=set()
def hold(ks):
    for k in held-ks:g.button_release(k)
    for k in ks-held:g.button_press(k)
    held.clear();held.update(ks)
da=lambda a,b:(a-b+64)%128-64
pf=[];f=0;last=None;im0=v("images");done=set();cur=None
while f<60*600:
    e=v("etat")
    if e!=last:
        print(f"{f/60:6.1f}s état {e} secteur {v('secteur')+1} vies {v('vies')} score {sc('score')*10}");last=e
    if seed==1 and (e,v("secteur")) not in done and e in(1,2,3,4) and f%60==0 and random.random()<.18:
        done.add((e,v("secteur")));shot(f"s{v('secteur')+1}-etat{e}-{f}")
    if e in(5,6):g.tick(100);shot("fin" if e==6 else "perdu");break
    pa,pr=v("pa"),v("pr")
    sec=v("secteur");pos=lambda a,r:(r*math.cos(a*math.pi/64),r*math.sin(a*math.pi/64))
    B=[(v("ba",i),v("br",i)) for i in range(6) if v("br",i)]
    E=[(v("ea",i),v("er",i),v("et",i)) for i in range(6) if v("et",i) in(1,2,3)]
    sp=.67 if pr>50 else 1.5
    def risque(d):
        n=0
        for t in range(0,44,4):
            q=pos(pa+d*sp*t,pr)
            for a,r in B:
                w=pos(a,r+t*(1 if sec>1 else .75))
                if max(abs(q[0]-w[0]),abs(q[1]-w[1]))<9:n+=60-t
            for a,r,k in E:
                w=pos(a,r+t*(2 if k==2 and r>13 else .33 if k==1 else .1))
                if r+t*.4>20 and max(abs(q[0]-w[0]),abs(q[1]-w[1]))<13:n+=60-t
        return n
    R3={d:risque(d) for d in(0,1,-1)};dang=R3[0]>0
    want=0
    if dang:want=min((1,-1,0),key=lambda d:R3[d])
    elif e==3:
        # viser entre les boucliers
        n=v("bouclier_n");k=128//n
        gaps=[(v("bouclier_a")+k*i+k//2)%128 for i in range(n)]
        d=min((da(x,pa) for x in gaps),key=abs);want=0 if abs(d)<3 else(1 if d>0 else -1)
    else:
        c=[da(v("ea",i),pa) for i in range(6) if v("et",i) in(1,2,3)]
        if c:
            d=min(c,key=abs);want=0 if abs(d)<3 else(1 if d>0 else -1)
    if want and not dang and R3[want]>0:want=0
    ks={"a"} if f%3 else set()
    if want:
        # touche qui donne ce sens de rotation d'après la moitié d'écran
        haut=64<=pa<128
        if cur is None or cur[0]!=want or not any(x in held for x in("left","right")):
            cur=(want,"right" if (want>0)==haut else "left")
        ks.add(cur[1])
    else:cur=None
    hold(ks);g.tick(2);f+=2
    if f%30==0:pf.append((v('images')-im0)%256);im0=v('images')
print("fluidité :",round(100*sum(pf)/max(1,30*len(pf))),"% , pire demi-seconde",min(pf),"images sur 30")
print("final état",v("etat"),"secteur",v("secteur")+1,"vies",v("vies"),"score",sc("score")*10)
