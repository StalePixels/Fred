#!/bin/sh
# Paints every picture again, and writes the palettes and the masks.
set -e
cd "$(dirname "$0")/../.."
python3 -B tools/map/items.py
python3 -B tools/map/check.py
rm -f art/loading/screen.png
for p in figures maze screens; do python3 -B tools/art/$p.py; done
docker run --rm --user "$(id -u):$(id -g)" -v "$PWD:$PWD" -w "$PWD" z88dk/z88dk:latest sh -c \
    'for n in night0 night1 night2 frame0 frame1 frame2; do z88dk-zx7 -f build/art/$n src/view/$n.zx7; done'
python3 -B - <<'P'
import sys
sys.path.insert(0, 'tools/art')
from look import COMMON, new, palette, stone_set
for n in range(6):
    new(8, 8, 0, palette(COMMON, stone_set(n))).save('build/art/stone%d.png' % (n + 1))
P
for n in 1 2 3 4 5 6; do tools/masks.py palette stone$n build/art/stone$n.png; done
tools/masks.py palette common art/fred/left0.png
tools/masks.py palette letters art/fred/left0.png
tools/masks.py palette best art/best/title.png
tools/masks.py palette loading art/loading/screen.png
tools/masks.py make
tools/masks.py check
