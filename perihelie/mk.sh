mkdir -p build
python3 gen.py && ../../tools/gbdk/bin/lcc -Ibuild -Wm-yn"PERIHELIE" -Wm-yS -Wl-j -o build/perihelie.gb main.c build/assets.c 2>&1 | grep -iE "warn|error"
