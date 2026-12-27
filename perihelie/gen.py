#!/usr/bin/env python3
"""Fabrique build/assets.c et .h : police, fond, sprites, tables de position, musique."""
import math, re
from pathlib import Path
R=Path(__file__).resolve().parent
SH={" ":0,".":1,"o":2,"#":3}
def sec(f):
    o=[]
    for l in (R/f).read_text(encoding="utf-8").splitlines():
        m=re.match(r"^\[(\w+) (\d+)\]$",l)
        if m:o.append((m[1],int(m[2]),[]))
        elif o and not l.startswith(";"):o[-1][2].append(l)
    return o
def t8(p,x,y):
    b=[]
    for j in range(8):
        r=[p[y+j][x+i] for i in range(8)]
        b+=[sum((v&1)<<(7-i) for i,v in enumerate(r)),sum((v>>1)<<(7-i) for i,v in enumerate(r))]
    return b
# police
font={}
for f,base in(("font8x8_basic.h",0),("font8x8_ext_latin.h",0xA0)):
    for i,m in enumerate(re.findall(r"^\s*\{((?:\s*0x[0-9A-Fa-f]{2}\s*,?){8})\s*\}",(R.parent/"vendor/font8x8"/f).read_text(errors="replace"),re.M)):
        font[chr(base+i)]=[int(v,16) for v in re.findall(r"0x\w\w",m)]
rev=lambda b:int(f"{b:08b}"[::-1],2)
CH=" 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZÉÈ!'.,:-+"
bg=[]
for c in CH: bg+=sum(([rev(b)]*2 for b in font[c]),[])
T_HEART=len(bg)//16
bg+=t8([[SH[c] for c in r] for r in["        "," ## ##  ","#######  ","#######  "," #####   ","  ###    ","   #     ","         "]],0,0)
T_BAR=len(bg)//16
bg+=t8([[0]*8]*2+[[3]*7+[0]]*4+[[0]*8]*2,0,0)
T_BIG=len(bg)//16
big=sorted(set("PERIHELIE"))
for c in big:
    g=[]
    for b in font[c]:
        r=sum(([3,3] if b>>i&1 else[0,0] for i in range(8)),[]);g+=[r,r]
    for x,y in((0,0),(8,0),(0,8),(8,8)):bg+=t8(g,x,y)
title=[T_BIG+big.index(c)*4 for c in "PERIHELIE"]
T_ACC=len(bg)//16
bg+=t8([[0]*8,[0]*8,[0]*4+[3]*4,[0]*3+[3]*4+[0],[0]*2+[3]*4+[0]*2,[0,0]+[3]*3+[0]*3,[0]*8,[0]*8],0,0)
# fond : anneaux de points autour de l'étoile, clignotant par la palette
W,H,CX,CY=160,144,80,76
def field():
    p=[[0]*W for _ in range(H)]
    def dot(x,y,c):
        x,y=int(round(x)),int(round(y))
        if 0<=x<W and 8<=y<H:p[y][x]=c
    # symétrie : on calcule un quart d'écran, le reste en miroir donne moins de tuiles différentes
    for k,(r,n) in enumerate(((14,16),(24,24),(48,32),(72,40))):
        for i in range(n):
            a=(i+.5)*2*math.pi/n;dot(CX-.5+r*math.cos(a),CY-.5+r*math.sin(a),1)
    for r,n in((36,48),(60,72)):
        for i in range(n):
            a=(i+.5)*2*math.pi/n;dot(CX-.5+r*math.cos(a),CY-.5+r*math.sin(a),2)
    for y in range(CY-9,CY+9):
        for x in range(CX-9,CX+9):
            d=math.hypot(x+.5-CX,y+.5-CY)
            if d<4:p[y][x]=3
            elif d<6.5:p[y][x]=2
            elif d<8.5 and (x+y)%2:p[y][x]=1
    import random
    rnd=random.Random(5)
    for _ in range(26):
        x,y=rnd.randrange(W),rnd.randrange(12,H)
        if math.hypot(x-CX,y-CY)>76:p[y][x]=rnd.choice((1,2,3))
    return p
F=field();seen={};fmap=[]
for y in range(0,H,8):
    for x in range(0,W,8):
        t=tuple(t8(F,x,y))
        if not any(t):fmap.append(0);continue
        if t not in seen:seen[t]=len(bg)//16;bg+=t
        fmap.append(seen[t])
nbg=len(bg)//16;assert nbg<=256,nbg
# vaisseau : 32 orientations, dessiné en vectoriel, le nez vers le centre
spr=[];ids={}
def quad16(p):
    return t8(p,0,0)+t8(p,0,8)+t8(p,8,0)+t8(p,8,8)
def inpoly(x,y,P):
    s=False
    for i in range(len(P)):
        (a,b),(c,d)=P[i],P[i-1]
        if (b>y)!=(d>y) and x<(c-a)*(y-b)/(d-b)+a:s=not s
    return s
WING=[(1.5,0),(-3.5,-7),(-5.5,-6),(-3.5,0),(-5.5,6),(-3.5,7)]
HULL=[(7.5,0),(2,-2.6),(-4.5,-2.2),(-4.5,2.2),(2,2.6)]
CAB=[(3.2,0),(0,-1.2),(-1.2,0),(0,1.2)]
FIRE=[(-4.5,-1.6),(-7.5,0),(-4.5,1.6)]
ids["VAISSEAU"]=0
for k in range(32):
    a=k*math.pi/16+math.pi # le nez pointe vers l'étoile
    p=[[0]*16 for _ in range(16)]
    for j in range(16):
        for i in range(16):
            n={0:0,1:0,2:0,3:0}
            for sy in(.17,.5,.83):
                for sx in(.17,.5,.83):
                    X,Y=i+sx-8,j+sy-8;u=X*math.cos(a)+Y*math.sin(a);v=-X*math.sin(a)+Y*math.cos(a)
                    n[3 if inpoly(u,v,CAB) else 1 if inpoly(u,v,HULL) else 2 if inpoly(u,v,WING) or inpoly(u,v,FIRE) else 0]+=1
            if n[0]<5:p[j][i]=max((1,2,3),key=lambda c:n[c])
    spr+=quad16(p)
for name,w,l in sec("sprites.txt"):
    ww=16 if w==16 else 8
    g=[[SH[c] for c in r.ljust(ww)] for r in l[:16]]
    assert len(g)==16 and all(len(r)==ww for r in g),(name,w,[len(r) for r in g])
    ids[f"{name}_{w}".upper()]=len(spr)//16
    spr+=quad16(g) if ww==16 else t8(g,0,0)+t8(g,0,8)
nspr=len(spr)//16
# sprites et fond se partagent les tuiles 128 à 255 : le fond passe après les sprites
assert max(nspr,128)+max(0,nbg-128)<=256,(nspr,nbg)
SUITE=max(nspr,128)
fmap=[t if t<128 else t-128+SUITE for t in fmap]
# table polaire : décalage x pour rayon 0..78 (pas de 2) et 128 angles
tab=[round(r*2*math.cos(a*math.pi/64))&255 for r in range(40) for a in range(128)]
N=["C","C#","D","D#","E","F","F#","G","G#","A","A#","B"]
def note(s,octv=0):
    if s=="-":return 0xFFFF
    if s==".":return 0
    m=re.match(r"([A-G]#?)(\d)",s);k=N.index(m[1])+12*(int(m[2])+1)
    return max(1,2048-round((65536 if octv else 131072)/(440*2**((k-69)/12))))
C=['#include "assets.h"'];Hh=["#ifndef A_H","#define A_H","#include <gb/gb.h>"]
def arr(n,d,t="uint8_t"):
    C.append(f"const {t} {n}[{len(d)}]={{{','.join(map(str,d))}}};");Hh.append(f"extern const {t} {n}[{len(d)}];")
D=lambda k,v:Hh.append(f"#define {k} {v}")
arr("bg_tiles",bg);arr("spr_tiles",spr);arr("champ",fmap);arr("titre_map",title);arr("polaire",tab)
D("NB_SUITE",max(0,nbg-128));D("SUITE",SUITE);D("NB_SPR",nspr);D("T_COEUR",T_HEART);D("T_ACCENT",T_ACC);D("T_BARRE",T_BAR)
for k,v in ids.items():D("S_"+k,v)
for name,sp,l in sec("music.txt"):
    m,b=[x.split() for x in l if x.strip()];assert len(m)==len(b),(name,len(m),len(b))
    arr("mel_"+name,[note(x) for x in m],"uint16_t");arr("bas_"+name,[note(x,1) for x in b],"uint16_t")
    D("LEN_"+name.upper(),len(m));D("VIT_"+name.upper(),sp)
for k,s in re.findall(r'^(\w+)=(.*)$',(R/"textes.txt").read_text(encoding="utf-8"),re.M):
    assert len(s)<=18,(k,len(s));arr("tx_"+k,[len(s)]+[CH.index(c) for c in s])
Hh.append("#endif")
(R/"build/assets.c").write_text("\n".join(C)+"\n");(R/"build/assets.h").write_text("\n".join(Hh)+"\n")
print(nbg,"tuiles de fond,",nspr,"tuiles de sprites")
