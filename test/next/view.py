#!/usr/bin/env python3
"""Compares the picture on the Next with what should be on it, pixel by pixel.

usage: view.py [-r] [NAME ...]     -r the release build; the games of test/rules/run.py

At the end of every tenth pass, the state of the rules says what is there. Sprite
memory and the tilemap must then have the pictures of art/ at those places, in the
right order. Run test/rules/run.py first, and tools/masks.py png for art/.
FRED_HARNESS is the folder of pinesy-harness.
"""
import concurrent.futures
import os
import shutil
import subprocess
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
for d in (('test', 'rules'), ('tools', 'art')):
    sys.path.insert(0, os.path.join(ROOT, *d))
from run import GAMES, OUT  # noqa: E402
from sheet import finished  # noqa: E402
HARNESS = os.environ.get('FRED_HARNESS') or sys.exit('FRED_HARNESS is not set: the folder of pinesy-harness')
BUILD = os.path.join(ROOT, 'build', 'release' if '-r' in sys.argv else 'debug')
CLEAR, W, H, PASSES = 227, 192, 176, 250
FRED = ['fred/' + n for n in ('left0', 'left1', 'left2', 'right0', 'right1', 'right2', 'rope_r0', 'rope_r1', 'rope_l0', 'rope_l1')]
MUMMY = ['mummy/' + n for n in ('left0', 'left1', 'fall_left', 'right0', 'right1', 'fall_right', 'gone')]
BONES = ['skeleton/' + n for n in ('left0', 'left1', 'left2', 'right0', 'right1', 'right2', 'climb0', 'climb1')]
ITEM = ['item/' + n for n in ('map', 'potion', 'bust', 'relief', 'cartridge', 'figure', 'mask', 'ankh')]
CELL = {'0': None, '1': 'stone1', '2': 'stone2', '3': 'stone3', '4': 'rope_top', '5': 'rope', '6': 'rope_end'}
cache = {}


def picture(name):
    if name not in cache:
        im = finished(name)
        cache[name] = (im.width, im.height, im.tobytes())
    return cache[name]


def expected(line, w, maze):
    """Indexes of the sprites, or CLEAR, and of the maze."""
    t = line.split()
    x, y, pic, raised = (int(v) for v in t[4:8])
    hurt = int(t[10])
    n = t.index('S')
    foot = y + (0 if raised else 1)
    ox, oy = x * 8 - 80, y * 8 - 64
    out = [CLEAR] * (W * H)

    def put(name, cx, cy, tint=0):
        pw, ph, p = picture(name)
        for r in range(ph):
            sy = cy * 8 - oy + r
            if 0 <= sy < H:
                for c in range(pw):
                    sx = cx * 8 - ox + c
                    v = p[r * pw + c]
                    if 0 <= sx < W and v != CLEAR:
                        out[sy * W + sx] = (0xC0 | v & 15) if tint else v

    b = t.index('B')
    if t[b + 1] == '1':
        put('shot/bullet', int(t[b + 2]), int(t[b + 3]))
    rest = t[n + 3:]
    for kind, word in zip('RDGMBLS', rest):
        size = 12 if kind == 'S' else 10
        for i in range(1, len(word), size):
            q = bytes.fromhex(word[i:i + size])
            st = q[4]
            put({'R': 'rat/r%d' % (st & 3), 'D': 'drop/d%d' % min(st & 7, 6), 'G': 'ghost/g%d' % ((st & 1) * 2 + (st >> 7)), 'M': MUMMY[min(q[0] >> 5, 6)],
                 'B': 'bat/b%d' % ((st & 1) * 2 + (st >> 7)), 'L': 'lizard/l%d' % (st & 7), 'S': BONES[q[5] if kind == 'S' else 0]}[kind], q[2], q[3])
    i = rest.index('I')
    word = rest[-1] if rest[-2] == 'U' else ''
    k = 0
    while k < len(word):
        if word[k] == '-':
            k += 1
            continue
        q = bytes.fromhex(word[k:k + 6])
        k += 6
        if q[2] & 3 != 3:
            put('puff/p%d' % (q[2] & 3), q[0] - 1, q[1])
    put(FRED[pic - 10], x, foot, hurt)
    for k in range(0, len(rest[i + 1]), 6):
        q = bytes.fromhex(rest[i + 1][k:k + 6])
        if q[2] < 128:
            put(ITEM[q[2]], q[0], q[1])
    flash, exit_x, _ = (int(v) for v in w.split()[1:])
    if flash:
        name = {True: 'left', False: 'right'}[pic < 13] + ('' if pic in (10, 13) else '_walk')
        put('shot/' + name, x - 1 if pic < 13 else x + 2, foot + 1, hurt)

    back = open(os.path.join(ROOT, 'src', 'view', 'back.bin'), 'rb').read()
    ground = [0] * (W * H)
    for cy in range(oy // 40, (oy + H) // 40 + 1):
        for cx in range(ox // 32, (ox + W) // 32 + 1):
            if cy < 0:
                name = 'sky'
            elif cx < 0 or cx > 32 or cy > 32:
                name = 'sand'
            elif cx == 32:
                name = 'stone1'
            elif cy == 0 and cx == exit_x:
                name = 'exit'
            else:
                name = CELL[maze[cy][cx]]
            p = picture('maze/' + name)[2] if name else None
            for r in range(40):
                sy = cy * 40 - oy + r
                if 0 <= sy < H:
                    for c in range(32):
                        sx = cx * 32 - ox + c
                        if 0 <= sx < W:
                            if p:
                                v = p[r * 32 + c]
                            else:
                                v = back[(r // 8 * 4 + c // 8) * 32 + r % 8 * 4 + c % 8 // 2]
                                v = 128 + (v & 15 if c & 1 else v >> 4)
                            ground[sy * W + sx] = v
    return out, ground


def shown(path):
    lines = open(path).read().splitlines()
    attributes, patterns, tiles, cells = (bytes.fromhex(x) for x in lines[:4])
    scroll_x, scroll_y = (int(v) for v in lines[4].split())
    out, count, size = [CLEAR] * (W * H), 0, len(attributes) // 128
    for n in range(127, -1, -1):
        a = attributes[n * size:n * size + size]
        if not a[3] & 128:
            continue
        count += 1
        x, y = (a[0] | (a[2] & 1) << 8) - 40, a[1] - 40
        p = (a[3] & 63) * 256 + (128 if a[4] & 64 else 0)
        for r in range(16):
            for c in range(16):
                v = patterns[p + r * 8 + c // 2]
                v = v & 15 if c & 1 else v >> 4
                if v != 3 and 0 <= y + r < H and 0 <= x + c < W:
                    out[(y + r) * W + x + c] = a[2] & 0xF0 | v
    ground = []
    for y in range(H):
        my = (y + 40 + scroll_y) % 256
        for x in range(W):
            mx = (x + 40 + scroll_x) % 320
            k = (my // 8 * 40 + mx // 8) * 2
            v = tiles[cells[k] * 32 + my % 8 * 4 + mx % 8 // 2]
            ground.append(cells[k + 1] & 0xF0 | (v & 15 if mx & 1 else v >> 4))
    return out, ground, count


def run(name):
    seeds, row, level, _, _ = GAMES[name]
    folder = os.path.join(OUT, name + '-view')
    shutil.rmtree(folder, ignore_errors=True)
    os.makedirs(folder)
    lines = open(os.path.join(OUT, name + '.ours')).read().splitlines()
    states, maze = {}, None
    for i, l in enumerate(lines):
        if l[0] == 'L':
            maze = l.split()[3:]
        elif l[0] == 'V':
            states[int(l.split()[1])] = (l, lines[i + 1], maze)
    n = min(PASSES, len(states) - 1)
    with open(folder + '.scn', 'w') as f:
        f.write('put %s/Fred.nex /fred/Fred.nex\nput %s/original/FRED.TAP /fred/FRED.TAP\nautostart .cd "/fred"\n'
                'autostart .nexload Fred.nex\nno-network\nmame -nothrottle\nkeytiming 0.1 0.1 0.1\nkey 13 4\nseconds %d\n' % (BUILD, ROOT, 18 + n // 3))
    env = dict(os.environ, FRED_MAP=os.path.join(BUILD, 'tmp', 'Fred.map'), FRED_OUT=folder + '.next', FRED_KEYS=os.path.join(OUT, name + '.keys'),
               FRED_SEEDS=seeds, FRED_ROW=str(row), FRED_LEVEL=str(level), FRED_PASSES=str(n), FRED_ROM=os.path.join(OUT, 'spectrum.rom'),
               FRED_VIEW=folder, FRED_LOCKSTEP=os.path.join(HERE, 'lockstep.lua'), PINESY_HARNESS_PROBE=os.path.join(HERE, 'view.lua'))
    subprocess.run([os.path.join(HARNESS, 'run.py'), folder + '.scn'], env=env, stdout=subprocess.DEVNULL)
    bad, most, total = [], 0, 0
    for p in sorted(int(x[:-4]) for x in os.listdir(folder) if x.endswith('.txt')):
        if p >= n or p not in states:
            continue
        got, ground, count = shown(os.path.join(folder, '%d.txt' % p))
        want, maze_want = expected(*states[p])
        total, most = total + 1, max(most, count)
        for what, a, b in (('sprites', got, want), ('maze', ground, maze_want)):
            d = [i for i in range(W * H) if a[i] != b[i]]
            if d:
                bad.append('pass %d: %d pixels of the %s differ, the first at %d, %d' % (p, len(d), what, d[0] % W, d[0] // W))
    return not bad and total >= 10, '%s: %d pictures, at most %d sprites. %s' % (name, total, most, '; '.join(bad[:5]))


if __name__ == '__main__':
    names = [a for a in sys.argv[1:] if a[0] != '-'] or list(GAMES)
    with concurrent.futures.ProcessPoolExecutor(4) as pool:
        results = list(pool.map(run, names))
    for ok, text in results:
        print(('ok    ' if ok else 'FAIL  ') + text)
    sys.exit(not all(ok for ok, _ in results))
