#!/usr/bin/env python3
"""Construit docs/perihelie/ à partir de la page de La Lanterne."""
import base64,re
from pathlib import Path
P=Path(__file__).resolve().parent;D=P.parent/"docs";O=D/"perihelie";O.mkdir(exist_ok=True)
s=(D/"index.html").read_text(encoding="utf-8")
def r(a,b):
    global s
    assert a in s,a
    s=s.replace(a,b)
r("La Lanterne</title>","Périhélie</title>");r("<h1>La Lanterne</h1>","<h1>Périhélie</h1>")
s=re.sub(r'(name="claude:search" content=")[^"]*','\\1Shoot em up circulaire rétro pour Game Boy, jouable dans le navigateur. On tourne autour d\'une étoile, on tire vers le centre et on saute entre deux orbites. Console de poche couleur sable, commandes tactiles et clavier.',s)
s=re.sub(r"/\* Mer du soir.*?\*/","/* Nuit prune, console sable, braise de l'étoile */",s)
r("--sea:#0e5a66;--deep:#0a434d;--shell:#f2674a;--edge:#c9452c;--sand:#ffe9c4;--ink:#2b1a1a","--sea:#3a1230;--deep:#260a20;--shell:#f3dfc1;--edge:#c9572b;--sand:#ff8a3d;--ink:#24101f")
r("[[222,232,170],[143,178,120],[62,112,100],[20,46,56]]","[[255,240,208],[245,150,80],[140,52,84],[26,12,34]]")
r("background:#cfdc9a","background:#1a0c22")
s=re.sub(r'<section class="help">.*?</section>','''<section class="help">
<p>Une étoile s'effondre. Tourne autour d'elle, tire vers le centre et détruis ses quatre noyaux.</p>
<p><b>Croix</b> : le vaisseau part du côté indiqué et continue de tourner. <b>A</b> maintenu : tir continu. <b>B</b> : changer d'orbite. Près de l'étoile, les points sont doublés. <b>Start</b> : pause.</p>
<p>Au clavier : flèches, X ou Espace pour A, W pour B, Entrée pour Start.</p>
<p>Une vraie ROM Game Boy de 32 Ko, inspirée du principe de <a href="https://hh.gbdev.io/game/wyrmhole/">WYRMHOLE</a> de Quinn Painter, écrite de zéro. Émulateur : <a href="https://github.com/binji/binjgb">binjgb</a>.</p>
</section>''',s,flags=re.S)
r('src="vendor/binjgb.js"','src="../vendor/binjgb.js"')
(O/"index.html").write_text(s,encoding="utf-8")
b=lambda p:base64.b64encode(p.read_bytes()).decode()
rom=P/"build/perihelie.gb"
(O/"game.js").write_text(f'// Généré par perihelie/web.py\nwindow.ROM_B64="{b(rom)}";\nwindow.WASM_B64="{b(D/"vendor/binjgb.wasm")}";\n')
(O/"perihelie.gb").write_bytes(rom.read_bytes())
