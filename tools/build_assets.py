#!/usr/bin/env python3
"""Transforme les fichiers texte de assets/ en tableaux C (build/assets.c et .h)."""
import re, sys, textwrap
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
A, OUT = ROOT / "assets", ROOT / "build"
SHADES = {" ": 0, ".": 1, "o": 2, "#": 3}


def sections(name):
    """Renvoie [(entête, suffixe, lignes)] ; les lignes ';' hors section sont des commentaires."""
    out = []
    for line in (A / name).read_text(encoding="utf-8").splitlines():
        m = re.match(r"^\[(.+?)\](!?)\s*$", line)
        if m:
            out.append((m[1], m[2], []))
        elif out and not line.startswith(";"):
            out[-1][2].append(line)
    return out


def grid(lines, w, h, name):
    rows = [l.ljust(w) for l in lines[:h]]
    if len(rows) != h or any(len(r) != w for r in rows):
        sys.exit(f"{name} : attendu {w}x{h}, trouvé {len(rows)} lignes de {sorted({len(r) for r in rows})}")
    if any(l.strip() for l in lines[h:]):
        sys.exit(f"{name} : trop de lignes")
    return rows


def tile(rows, x, y):
    """8x8 pixels -> 16 octets au format 2bpp de la Game Boy."""
    b = []
    for r in rows[y:y + 8]:
        px = [SHADES[c] for c in r[x:x + 8]]
        b.append(sum((p & 1) << (7 - i) for i, p in enumerate(px)))
        b.append(sum((p >> 1) << (7 - i) for i, p in enumerate(px)))
    return b


def quad(rows, order):
    return sum((tile(rows, x, y) for x, y in order), [])


# --- police ------------------------------------------------------------
def load_font():
    font = {}
    for file, base in (("font8x8_basic.h", 0), ("font8x8_ext_latin.h", 0xA0)):
        text = (ROOT / "vendor/font8x8" / file).read_text(encoding="utf-8", errors="replace")
        for i, m in enumerate(re.findall(r"^\s*\{((?:\s*0x[0-9A-Fa-f]{2}\s*,?){8})\s*\}", text, re.M)):
            font[chr(base + i)] = [int(v, 16) for v in re.findall(r"0x[0-9A-Fa-f]{2}", m)]
    return font


FONT = load_font()
CHARS = [chr(c) for c in range(32, 127)] + list("éèêàâçùûîôÉÀÊ")
rev = lambda b: int(f"{b:08b}"[::-1], 2)
bg = []
for ch in CHARS:
    bg += sum(([rev(b)] * 2 for b in FONT[ch]), [])
BOX = [  # coins, bords, flèche "suite"
    [" " * 8, " " + "#" * 7, " #" + " " * 6, " # #####", " # #    ", " # #    ", " # #    ", " # #    "],
    [" " * 8, "#" * 8, " " * 8, "#" * 8] + [" " * 8] * 4,
    [" # #    "] * 8,
    [" " * 8] * 2 + [" #######", "  ##### ", "   ###  ", "    #   ", " " * 8, " " * 8],
]
flip = lambda t: [r[::-1] for r in t]
BOXES = [BOX[0], flip(BOX[0]), BOX[0][::-1], flip(BOX[0][::-1]), BOX[1], BOX[1][::-1], BOX[2], flip(BOX[2]), BOX[3]]
T_BOX = len(CHARS)
for b in BOXES:
    bg += tile(b, 0, 0)

# --- titre en lettres doublées ------------------------------------------
T_TITLE = len(bg) // 16
title_chars = sorted(set("LALANTERNE"))
for ch in title_chars:
    big = []
    for b in FONT[ch]:
        row = "".join(("##" if b >> i & 1 else "  ") for i in range(8))
        big += [row, row]
    bg += quad(big, [(0, 0), (8, 0), (0, 8), (8, 8)])
title_map = lambda w: [T_TITLE + title_chars.index(c) * 4 for c in w]

# --- décor ---------------------------------------------------------------
BGQ = [(0, 0), (8, 0), (0, 8), (8, 8)]
T_META = len(bg) // 16
metas, solid, extra = {}, [], {}
for name, bang, lines in sections("tiles.txt"):
    q = quad(grid(lines, 16, 16, f"tiles.txt [{name}]"), BGQ)
    if name == "w2":            # 2e image de l'eau, chargée en alternance
        extra["water2"] = q
        continue
    if name == "w":
        extra["water1"] = q
    metas[name] = len(metas)
    solid.append(1 if bang or name == "w" else 0)
    bg += q
half = [l for l in (A / "lighthouse.txt").read_text(encoding="utf-8").splitlines() if not l.startswith(";")]
half = grid(half, 16, 64, "lighthouse.txt")
tower = [r + r[::-1] for r in half]
for i in range(8):
    x, y = (i % 2) * 16, (i // 2) * 16
    metas[str(i)] = len(metas)
    solid.append(1)
    bg += quad([r[x:x + 16] for r in tower[y:y + 16]], BGQ)
n_bg = len(bg) // 16
if n_bg > 256:
    sys.exit(f"{n_bg} tuiles de décor : la Game Boy n'en accepte que 256")

# --- sprites (mode 8x16 : deux colonnes) -----------------------------------
spr, spr_id = [], {}
for name, _, lines in sections("sprites.txt"):
    spr_id[name] = len(spr) // 16
    spr += quad(grid(lines, 16, 16, f"sprites.txt [{name}]"), [(0, 0), (0, 8), (8, 0), (8, 8)])
if n_bg > 128 and len(spr) // 16 > 128:
    sys.exit("trop de sprites")

# --- salles ----------------------------------------------------------------
rooms = []
for name, _, lines in sections("maps.txt"):
    rows = [l for l in lines if l.strip()]
    if len(rows) != 9 or any(len(r) != 10 for r in rows):
        sys.exit(f"maps.txt [{name}] : attendu 10x9")
    rooms.append((name, [metas[c] for r in rows for c in r]))

# --- dialogues ---------------------------------------------------------------
def encode(text):
    try:
        return [CHARS.index(c) for c in text]
    except ValueError:
        sys.exit(f"caractère non disponible dans : {text!r}")


NL, PAGE, END = 0xFD, 0xFE, 0xFF
texts = []
for name, _, lines in sections("dialogues.txt"):
    pages = []
    for para in re.split(r"\n\s*\n", "\n".join(lines).strip()):
        flat = re.sub(r" ([!?:;])", "\u0001\\1", " ".join(para.split()))  # jamais de "!" en début de ligne
        wrapped = [l.replace("\u0001", " ") for l in textwrap.wrap(flat, 18, break_on_hyphens=False)]
        pages += [wrapped[i:i + 3] for i in range(0, len(wrapped), 3)]
    data = []
    for i, p in enumerate(pages):
        if i:
            data.append(PAGE)
        for j, l in enumerate(p):
            if j:
                data.append(NL)
            data += encode(l)
    texts.append((name, data + [END]))

# --- musique -----------------------------------------------------------------
NOTES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]


def note(s):
    if s == "-":
        return 0xFFFF
    if s == ".":
        return 0
    m = re.match(r"^([A-G]#?)(\d)$", s)
    midi = NOTES.index(m[1]) + 12 * (int(m[2]) + 1)
    return 2048 - round(131072 / (440 * 2 ** ((midi - 69) / 12)))


songs = []
for head, _, lines in sections("music.txt"):
    name, speed = head.split()
    mel, bass = [[note(n) for n in l.split()] for l in lines if l.strip()]
    if len(mel) != len(bass):
        sys.exit(f"music.txt [{name}] : mélodie {len(mel)} pas, basse {len(bass)} pas")
    songs.append((name, int(speed), mel, bass))

# --- écriture ------------------------------------------------------------------
c = ['#include "assets.h"', "// Fichier généré par tools/build_assets.py : modifiez plutôt assets/"]
h = ["#ifndef ASSETS_H", "#define ASSETS_H", "#include <gb/gb.h>"]


def arr(name, data, typ="uint8_t"):
    c.append(f"const {typ} {name}[{len(data)}] = {{{','.join(map(str, data))}}};")
    h.append(f"extern const {typ} {name}[{len(data)}];")


define = lambda k, v: h.append(f"#define {k} {v}")
arr("bg_tiles", bg); define("BG_COUNT", n_bg)
arr("spr_tiles", spr); define("SPR_COUNT", len(spr) // 16)
arr("water1", extra["water1"]); arr("water2", extra["water2"])
arr("meta_solid", solid)
arr("title_la", title_map("LA")); arr("title_lanterne", title_map("LANTERNE"))
define("T_BOX", T_BOX); define("T_META", T_META)
ID = {"w": "WATER", "B": "BUSH", "P": "SIGN", "U": "BUCKET", "O": "LAMP", "O2": "LAMP_ON", "X": "EXIT", "g": "GRASS"}
for k, v in ID.items():
    define(f"M_{v}", metas[k])
for i in range(8):
    if i == 0: define("M_TOWER", metas["0"])
for k, v in spr_id.items():
    define(f"S_{k.upper()}", v)
for i, (n, d) in enumerate(rooms):
    define(f"ROOM_{n.upper()}", i)
arr("rooms", sum((d for _, d in rooms), []))
for n, d in texts:
    arr(f"txt_{n}", d)
define("CH_SPACE", 0); define("TX_NL", NL); define("TX_PAGE", PAGE); define("TX_END", END)
for label, s in (("press", "Appuie sur START"), ("sub", "une nuit au phare")):
    arr(f"lbl_{label}", encode(s)); define(f"LBL_{label.upper()}_LEN", len(s))
for n, sp, m, b in songs:
    arr(f"mel_{n}", m, "uint16_t"); arr(f"bas_{n}", b, "uint16_t")
    define(f"LEN_{n.upper()}", len(m)); define(f"SPEED_{n.upper()}", sp)
h.append("#endif")
OUT.mkdir(exist_ok=True)
(OUT / "assets.c").write_text("\n".join(c) + "\n", encoding="utf-8")
(OUT / "assets.h").write_text("\n".join(h) + "\n", encoding="utf-8")
print(f"{n_bg}/256 tuiles de décor, {len(spr)//16}/128 tuiles de sprites, {len(texts)} dialogues")
