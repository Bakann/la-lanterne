# GBDK_HOME : dossier d'installation de GBDK-2020 (https://github.com/gbdk-2020/gbdk-2020)
GBDK_HOME ?= ../tools/gbdk
LCC = $(GBDK_HOME)/bin/lcc
ROM = build/la-lanterne.gb

all: $(ROM) web

build/assets.c: tools/build_assets.py $(wildcard assets/*.txt)
	python3 tools/build_assets.py

$(ROM): src/main.c build/assets.c
	$(LCC) -Ibuild -Wm-yn"LANTERNE" -Wl-j -Wm-yS -o $@ src/main.c build/assets.c

web: docs/game.js
docs/game.js: $(ROM) tools/build_web.py docs/vendor/binjgb.wasm
	python3 tools/build_web.py

test: $(ROM)
	python3 tests/playthrough.py

clean:
	rm -rf build

.PHONY: all web test clean
