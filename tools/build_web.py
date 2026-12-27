#!/usr/bin/env python3
"""Range la ROM et l'émulateur (wasm) dans docs/game.js, pour une page sans serveur."""
import base64
from pathlib import Path
R = Path(__file__).resolve().parent.parent
b64 = lambda p: base64.b64encode((R / p).read_bytes()).decode()
(R / "docs/game.js").write_text(
    "// Généré par tools/build_web.py\n"
    f'window.ROM_B64="{b64("build/la-lanterne.gb")}";\n'
    f'window.WASM_B64="{b64("docs/vendor/binjgb.wasm")}";\n')
(R / "docs/la-lanterne.gb").write_bytes((R / "build/la-lanterne.gb").read_bytes())
