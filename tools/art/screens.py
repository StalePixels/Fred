#!/usr/bin/env python3
"""Paints the full screens and the pieces of the panel.

art/loading/screen, art/best/* and art/panel/udg are over the original's. The
night behind the menus and the frame of the game are drawn here from nothing: they
go to src/view/night0.zx7 and so on, 256 x 192 pixels of one byte in three parts.
"""
import math
import os
import random

from PIL import Image, ImageDraw

from look import CLEAR, FRAME, LETTERS, ROOT, UI, new, original, palette, save


def mix(a, b, t):
    return tuple(round(p + (q - p) * t) for p, q in zip(a, b))


def rows(first, stops, n):
    """n colours along the stops, at the indexes from `first`."""
    out = {}
    for i in range(n):
        t = i / (n - 1) * (len(stops) - 1)
        k = min(int(t), len(stops) - 2)
        out[first + i] = mix(stops[k], stops[k + 1], t - k)
    return out


# --- the loading screen: its palette is its own -------------------------------

LOAD = {0: (0, 0, 0)}
LOAD.update(rows(1, [(0, 0, 2), (1, 0, 3), (3, 1, 3), (6, 2, 2), (7, 4, 1), (7, 5, 2)], 16))     # sky
LOAD.update(rows(17, [(6, 4, 2), (5, 3, 1), (4, 2, 1), (3, 1, 0)], 8))                         # sand
LOAD.update(rows(25, [(7, 7, 5), (7, 7, 2), (7, 5, 0), (6, 3, 0), (5, 1, 0)], 12))             # logo
LOAD.update({40: (2, 1, 0), 41: (3, 2, 1), 42: (5, 3, 2), 43: (6, 5, 3), 44: (7, 6, 4), 45: (7, 7, 5), 46: (4, 3, 1)})  # stone
LOAD.update({50: (0, 1, 4), 51: (1, 2, 6), 52: (2, 4, 7), 53: (4, 2, 0), 54: (6, 4, 0), 55: (7, 6, 1), 56: (7, 7, 4),
             57: (5, 3, 1), 58: (6, 5, 2), 59: (7, 6, 3), 60: (2, 1, 1), 61: (7, 7, 7), 62: (7, 1, 0), 63: (1, 5, 3), 64: (5, 6, 7)})


def inside(points):
    im = Image.new('1', (256, 192))
    ImageDraw.Draw(im).polygon(points, fill=1, outline=1)
    return im.load()


def components(px, w, h):
    of, parts = {}, []
    for sy in range(h):
        for sx in range(w):
            if (sx, sy) in of:
                continue
            v, part, todo = px[sx, sy], [], [(sx, sy)]
            of[sx, sy] = len(parts)
            while todo:
                x, y = todo.pop()
                part.append((x, y))
                for a, b in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
                    if 0 <= a < w and 0 <= b < h and (a, b) not in of and px[a, b] == v:
                        of[a, b] = len(parts)
                        todo.append((a, b))
            parts.append(part)
    return of, parts


def loading():
    im = original_bits()
    px = im.load()
    of, parts = components(px, 256, 192)
    out = new(256, 192, 0, palette(LOAD))
    o = out.load()
    sphinx = inside([(0, 134), (0, 95), (6, 82), (12, 72), (20, 64), (30, 61), (52, 61), (60, 66), (66, 74), (67, 87), (71, 91), (75, 100),
                     (76, 118), (73, 121), (72, 134)])
    pyramids = inside([(86, 107), (101, 93), (107, 98), (119, 89), (147, 106), (138, 111), (96, 111)])
    neck = inside([(186, 124), (222, 124), (222, 167), (186, 167)])
    rnd = random.Random(7)
    stars = {(rnd.randrange(256), rnd.randrange(60)) for _ in range(70)}
    sun = (112, 104)
    for y in range(192):
        for x in range(256):
            ink = px[x, y]
            back = 1 + min(15, y * 16 // 112) if y < 112 else 17 + min(7, (y - 112) // 10)
            if not ink and y < 112 and (x - sun[0]) ** 2 + (y - sun[1]) ** 2 < 900:
                back = 45 if (x - sun[0]) ** 2 + (y - sun[1]) ** 2 < 700 else 16
            if (x, y) in stars and y < 60:
                back = 64
            c = back
            if y < 69 and 62 <= x <= 192 and not (x >= 164 and y > 62):
                if ink:                                         # the name
                    c = 25 + min(11, (y - 4) * 12 // 65)
                    if len(parts[of[x, y]]) < 260:
                        c = 25 + min(11, (y - 4) * 12 // 65) // 2
                elif any(0 <= x - a < 256 and 0 <= y - b and px[x - a, y - b] and len(parts[of[x - a, y - b]]) >= 260 for a, b in ((1, 1), (2, 2), (1, 2))):
                    c = 40
            elif x < 78 and sphinx[x, y]:
                if ink:
                    c = 40 if len(parts[of[x, y]]) > 60 else 41
                else:
                    c = 45 if x > 60 else 44 if x > 44 else 43 if x > 24 else 42
            elif x < 78 and ink and y < 135:
                c = 40
            elif 84 <= x <= 149 and pyramids[x, y] and y <= 111:
                c = (41 if len(parts[of[x, y]]) > 60 else 46) if ink else (43 if x < 103 else 44)
            elif x >= 152 and y >= 49:
                big = len(parts[of[x, y]])
                if ink:
                    c = 60
                    if big > 40:
                        c = 50 if y > 150 or x < 160 or x > 248 else 51
                        if x < 185:
                            c = 51 if y < 150 else 50
                elif of[x, y] != 0:
                    if 180 <= x <= 229 and 86 <= y <= 140 and big > 900:    # the face
                        c = 59 if x < 196 else 58 if x < 216 else 57
                        if y > 128:
                            c = max(57, c - 1)
                    elif 196 <= x <= 212 and y >= 134:                      # the beard
                        c = 52 if (y // 3) & 1 else 51
                    elif 196 <= x <= 212 and y <= 72:                       # the snake
                        c = 63 if y > 58 else 55
                    elif big < 60 and 184 <= x <= 224 and 96 <= y <= 106:
                        c = 61
                    elif 172 <= x <= 237 and 96 <= y <= 117 and (x < 181 or x > 228):
                        c = 58 if x < 200 else 57
                    else:
                        c = 56 if x < 175 else 55 if x < 215 else 54
                elif neck[x, y]:
                    c = 57 if x < 204 else 53
            elif ink:                                           # the words
                c = 62 if 87 <= x <= 95 and 135 <= y <= 144 else 40 if y < 150 else 45
            o[x, y] = c
    save('loading/screen', out)


def original_bits():
    """The loading screen: True where the original has ink."""
    with open(os.path.join(ROOT, 'original', 'FRED.TAP'), 'rb') as f:
        d = f.read()[475:475 + 6912]
    im = Image.new('L', (256, 192))
    for y in range(192):
        for x in range(256):
            im.putpixel((x, y), d[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - (x & 7)) & 1)
    return im


# --- the menus: palette `best` ------------------------------------------------

BEST = {0: (0, 0, 0)}
BEST.update(rows(1, [(0, 0, 1), (0, 0, 2), (0, 1, 3), (1, 1, 3), (2, 1, 4)], 12))               # night
BEST.update({14: (7, 7, 6), 15: (3, 3, 5), 16: (6, 6, 4), 17: (7, 7, 5), 18: (5, 5, 3)})         # stars, moon
BEST.update({20: (0, 0, 1), 21: (1, 0, 1), 22: (1, 1, 2), 23: (2, 1, 2), 24: (3, 2, 3)})         # pyramids
BEST.update(rows(28, [(3, 2, 2), (2, 1, 1), (1, 1, 1), (1, 0, 0)], 8))                          # sand
BEST.update(rows(40, [(7, 7, 5), (7, 7, 1), (7, 5, 0), (6, 3, 0), (5, 1, 0)], 10))              # gold letters
BEST.update({52: (2, 1, 0), 53: (2, 2, 3), 54: (4, 4, 5), 55: (5, 5, 6), 56: (6, 6, 7), 57: (7, 7, 7), 58: (1, 1, 1)})   # graves
BEST.update({60: (0, 2, 0), 61: (1, 4, 1), 62: (3, 6, 1), 63: (7, 2, 3)})                       # wreath
BEST[76] = (0, 0, 1)                                                                            # shadow of a letter
BEST.update(LETTERS)


def night():
    pal = palette(BEST)
    out = new(256, 192, 1, pal)
    o = out.load()
    d = ImageDraw.Draw(out)
    for y in range(192):
        d.line([(0, y), (255, y)], fill=1 + min(11, y * 12 // 150))
    rnd = random.Random(3)
    for _ in range(110):
        x, y = rnd.randrange(256), rnd.randrange(130)
        o[x, y] = 14 if rnd.random() < 0.35 else 15
    d.ellipse([228, 43, 246, 61], fill=17)
    d.ellipse([223, 40, 241, 58], fill=4)
    for cx, top, wide in ((60, 112, 58), (196, 122, 44), (128, 138, 30)):
        for y in range(top, 172):
            half = (y - top) * wide // (172 - top)
            for x in range(max(0, cx - half), min(255, cx + half) + 1):
                edge = cx + (y - top) // 6
                step = (y - top) // 5 * 5 == y - top
                o[x, y] = (22 if step else 23) if x < edge else (20 if step else 21)
    for x in range(256):
        top = 164 + round(5 * math.sin(x / 38) + 3 * math.sin(x / 17 + 1))
        for y in range(top, 192):
            o[x, y] = 24 if y == top else 28 + min(7, (y - top) // 4)
    return out


def best():
    pal = palette(BEST)
    src = original('best/title')
    px = src.load()
    w, h = src.size
    out = new(w, h, CLEAR, pal)
    o = out.load()
    for y in range(h):
        for x in range(w):
            if px[x, y]:
                o[x, y] = 40 + y * 10 // h
            elif any(0 <= x + a < w and 0 <= y + b < h and px[x + a, y + b] for a in (-1, 0, 1) for b in (-1, 0, 1)):
                o[x, y] = 52
    save('best/title', out)

    # The colours of the original say what a pixel is: white stone, black, or green.
    with open(os.path.join(ROOT, 'original', 'FRED.TAP'), 'rb') as f:
        mem = f.read()[475:]
    inks, cells = mem[0x82F6 - 0x4000:][:4], mem[0x82FA - 0x4000:][:72]
    src = original('best/graves')
    px = src.load()
    w, h = src.size
    kind = {}
    for y in range(h):
        for x in range(w):
            n = (y >> 3) * 32 + (x >> 3)
            a = inks[cells[n >> 2] >> (n & 3) * 2 & 3]
            kind[x, y] = a & 7 if px[x, y] else a >> 3 & 7
    # black that joins the edge is the night
    away, todo = set(), [(x, y) for x in range(w) for y in range(h) if (x in (0, w - 1) or y in (0, h - 1)) and kind[x, y] == 0]
    while todo:
        p = todo.pop()
        if p in away:
            continue
        away.add(p)
        for q in ((p[0] + 1, p[1]), (p[0] - 1, p[1]), (p[0], p[1] + 1), (p[0], p[1] - 1)):
            if kind.get(q) == 0:
                todo.append(q)
    out = new(w, h, CLEAR, pal)
    o = out.load()
    for (x, y), k in kind.items():
        if (x, y) in away:
            continue
        if k == 0:
            o[x, y] = 58
        elif k == 4:
            o[x, y] = 60 if (x, y + 1) in kind and kind[x, y + 1] != 4 else 62 if kind.get((x, y - 1)) != 4 else 61
        elif (x - 1, y) in away or (x, y - 1) in away:
            o[x, y] = 57
        elif (x + 1, y) in away or (x + 2, y) in away or (x, y + 1) in away or y == h - 1:
            o[x, y] = 53
        else:
            o[x, y] = 56 if y < 12 else 55 if y < 40 or y > 60 else 54
    save('best/graves', out)


# --- the game: palette common --------------------------------------------------

def udg():
    im = original('panel/udg')
    px = im.load()
    out = new(8, 168)
    o = out.load()
    for y in range(168):
        n = y // 8
        for x in range(8):
            if px[x, y]:
                if n < 3:
                    c = UI['white']                                 # letters of a name
                elif n < 13:
                    c = UI['gold'] if y % 8 < 5 else UI['amber']    # digits
                elif n == 13:
                    c = UI['white']
                else:
                    c = UI['g5'] if n == 14 else UI['gold']
                o[x, y] = c
    save('panel/udg', out)


def frame():
    out = new(256, 192, FRAME['s3'])
    o = out.load()
    d = ImageDraw.Draw(out)
    for y in range(192):                                            # blocks of 16 x 8
        for x in range(256):
            row = y // 8
            bx, by = (x + (8 if row & 1 else 0)) % 16, y % 8
            o[x, y] = FRAME['s1' if by == 7 or bx == 15 else 's5' if by == 0 else 's4' if bx == 0 else 's3']

    def well(x0, y0, x1, y1, inside_, wide=1):
        for n in range(wide):
            d.rectangle([x0 - 2 - n, y0 - 2 - n, x1 + 2 + n, y1 + 2 + n], outline=FRAME['s2'])
        d.line([(x0 - 1, y1 + 1), (x1 + 1, y1 + 1), (x1 + 1, y0 - 1)], fill=FRAME['s6'])
        d.line([(x0 - 1, y1 + 1), (x0 - 1, y0 - 1), (x1 + 1, y0 - 1)], fill=FRAME['d'])
        d.rectangle([x0, y0, x1, y1], fill=inside_)

    def label(y):
        d.rectangle([206, y - 1, 249, y + 8], fill=FRAME['s2'])
        d.line([(206, y - 2), (249, y - 2)], fill=FRAME['s5'])
        d.line([(206, y + 9), (249, y + 9)], fill=FRAME['d'])

    well(8, 8, 199, 183, UI['black'])
    well(208, 8, 247, 31, UI['dblue'])
    label(40)
    well(208, 51, 247, 90, UI['dblue'])
    label(97)
    well(208, 108, 247, 129, UI['black'])
    label(136)
    well(208, 147, 247, 154, UI['dblue'])
    label(160)
    well(208, 171, 247, 178, UI['dblue'])
    return out


def write(name, im):
    """Three parts of 16K, which all.sh packs."""
    data = im.tobytes()
    for n in range(3):
        with open(os.path.join(ROOT, 'build', 'art', '%s%d' % (name, n)), 'wb') as f:
            f.write(data[n * 16384:n * 16384 + 16384])


if __name__ == '__main__':
    loading()
    best()
    udg()
    for name, im in (('night', night()), ('frame', frame())):
        path = os.path.join(ROOT, 'build', 'art', name + '.png')
        os.makedirs(os.path.dirname(path), exist_ok=True)
        im.save(path)
        write(name, im)
