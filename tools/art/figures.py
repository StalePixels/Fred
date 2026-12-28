#!/usr/bin/env python3
"""Paints everything that moves, and the items: art/fred, rat, drop, ghost,
mummy, bat, lizard, skeleton, shot, puff, item, scene. Needs build/map/, which
tools/map/check.py writes.

A figure is divided into regions, and each has a ramp of colours. The light comes
from above and from the left: a pixel with nothing above or left of it is light, one
with nothing below or right of it is dark. A dark pixel of the original that is
closed in by the figure is a line.
"""
from PIL import Image, ImageOps

from look import (BONE, CLEAR, FRAME, FRED, FUR, GEM, GOLD, SPOOK, UI, new, original, save_strip)


def outside(im):
    """The dark pixels that join the edge of the picture, or a large hole."""
    w, h = im.size
    px = im.load()
    out, seen = set(), set()
    for sy in range(h):
        for sx in range(w):
            if px[sx, sy] or (sx, sy) in seen:
                continue
            part, todo, edge = [], [(sx, sy)], False
            seen.add((sx, sy))
            while todo:
                x, y = todo.pop()
                part.append((x, y))
                edge |= x in (0, w - 1) or y in (0, h - 1)
                for a, b in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
                    if 0 <= a < w and 0 <= b < h and not px[a, b] and (a, b) not in seen:
                        seen.add((a, b))
                        todo.append((a, b))
            if edge or len(part) >= HOLE:
                out.update(part)
    return out


HOLE = 12


def between(im, away):
    """Dark pixels of `away` in a gap of 1 or 2 pixels are lines of the figure too."""
    w, h = im.size
    px = im.load()

    def near(x, y, dx, dy):
        for n in (1, 2):
            a, b = x + n * dx, y + n * dy
            if not (0 <= a < w and 0 <= b < h):
                return 9
            if px[a, b]:
                return n
        return 9

    return {(x, y) for x, y in away
            if near(x, y, 0, -1) + near(x, y, 0, 1) <= 3 or near(x, y, -1, 0) + near(x, y, 1, 0) <= 3}


def paint(im, regions, line, spots=(), gaps=False):
    """regions: (x0, y0, x1, y1, ramp), the last that has a pixel wins. A ramp is
    dark, middle, light. spots: {(x, y): colour}."""
    w, h = im.size
    px = im.load()
    away = outside(im)
    if gaps:
        away -= between(im, away)
    out = new(w, h)
    o = out.load()

    def ink(x, y):
        return 0 <= x < w and 0 <= y < h and px[x, y]

    def empty(x, y):
        return not (0 <= x < w and 0 <= y < h) or (x, y) in away

    for y in range(h):
        for x in range(w):
            if not px[x, y]:
                o[x, y] = CLEAR if (x, y) in away else line
                continue
            ramp = None
            for x0, y0, x1, y1, r in regions:
                if x0 <= x <= x1 and y0 <= y <= y1:
                    ramp = r
            dark, middle, light = ramp
            if (empty(x, y + 1) and y + 1 < h or empty(x + 1, y) and x + 1 < w) and (ink(x, y - 1) or ink(x - 1, y)):
                o[x, y] = dark
            elif empty(x, y - 1) or empty(x - 1, y):
                o[x, y] = light
            else:
                o[x, y] = middle
    for (x, y), c in dict(spots).items():
        o[x, y] = c
    return out


def mirror(im):
    out = ImageOps.mirror(im)
    out.putpalette(im.getpalette())
    return out


def ramp(d, *names):
    return tuple(d[n] for n in names)


# --- Fred ---
HAT = ramp(FRED, 'hat1', 'hat2', 'hat3')
SKIN = ramp(FRED, 'skin1', 'skin2', 'skin2')
SHIRT = ramp(FRED, 'shirt1', 'shirt2', 'shirt3')
LEGS = ramp(FRED, 'leg1', 'leg2', 'leg2')
SHOE = ramp(FRED, 'shoe1', 'shoe2', 'hat2')
GUN = ramp(FRED, 'gun', 'gun', 'white')
CORD = ramp(FRED, 'hat1', 'hat2', 'hat3')


def box(r, x0=0, y0=0, x1=99, y1=99):
    return (x0, y0, x1, y1, r)



def freds():
    walk = {
        'left0': [box(SHIRT), box(HAT, y1=4), box(SKIN, y0=5, y1=10), box(SKIN, x1=10, y0=13, y1=21), box(GUN, x1=6, y0=13, y1=15),
                  box(SKIN, x0=20, y0=19, x1=25, y1=22), box(LEGS, x0=12, y0=19, x1=19, y1=26), box(SHOE, y0=27)],
        'left1': [box(SHIRT), box(HAT, y1=5), box(SKIN, y0=6, y1=11), box(SKIN, x1=10, y0=14, y1=22), box(GUN, x1=6, y0=14, y1=16),
                  box(SKIN, x0=26, y0=15, x1=31, y1=19), box(LEGS, x0=8, y0=20, x1=24, y1=27), box(SHOE, x1=8, y0=24), box(SHOE, x0=24, y0=24)],
        'left2': [box(SHIRT), box(HAT, y1=5), box(SKIN, y0=6, y1=11), box(SKIN, x1=11, y0=14, y1=22), box(GUN, x1=6, y0=14, y1=16),
                  box(LEGS, x0=12, y0=20, x1=24, y1=25), box(SHOE, x1=15, y0=24), box(SHOE, x0=21, y0=24)],
    }
    for n, (name, regions) in enumerate(walk.items()):
        im = paint(original('fred/' + name), regions, FRED['line'], gaps=True)
        save_strip('fred/' + name, im)
        save_strip('fred/' + name.replace('left', 'right'), mirror(im))
    climb = {
        'rope_r0': [box(SHIRT), box(HAT, x0=18, y1=5), box(SKIN, x0=18, y0=6, y1=11), box(CORD, x1=17, y1=8), box(SKIN, x1=19, y0=9, y1=20),
                    box(LEGS, x0=18, y0=20, y1=24), box(SHOE, x1=20, y0=21)],
        'rope_r1': [box(SHIRT), box(HAT, x0=18, y1=4), box(SKIN, x0=18, y0=5, y1=10), box(CORD, x1=17, y1=5), box(SKIN, x1=19, y0=6, y1=20),
                    box(LEGS, x0=18, y0=20, y1=24), box(SHOE, x1=20, y0=21)],
    }
    for name, regions in climb.items():
        im = paint(original('fred/' + name), regions, FRED['line'], gaps=True)
        save_strip('fred/' + name, im)
        save_strip('fred/' + name.replace('_r', '_l'), mirror(im))


# --- the others ---
BAT = ramp(FUR, 'bat1', 'bat2', 'bat3')
RAT = ramp(FUR, 'rat1', 'rat2', 'rat3')
SHEET = ramp(SPOOK, 'sheet1', 'sheet3', 'sheet3')
ACID = ramp(SPOOK, 'acid1', 'acid2', 'acid3')
LIZ = ramp(SPOOK, 'liz1', 'liz2', 'liz3')
BONES = ramp(BONE, 'bone1', 'bone2', 'bone3')
WRAP = ramp(BONE, 'wrap2', 'wrap3', 'bone2')


def holes(im, colour, y1=99, line=None):
    """Lines in the upper part are eyes."""
    px = im.load()
    for y in range(min(y1, im.height)):
        for x in range(im.width):
            if px[x, y] == line:
                px[x, y] = colour
    return im


def shade_ghost(im):
    """Folds: the sheet is darker to the right of its line and at the hem."""
    px = im.load()
    for y in range(im.height):
        row = [x for x in range(im.width) if px[x, y] not in (CLEAR, SPOOK['line'])]
        for x in row:
            if x >= row[-1] - 1 and y > 6:
                px[x, y] = SPOOK['sheet1']
            elif x >= row[0] + (row[-1] - row[0]) * 0.62 and y > 10 or y >= 29:
                px[x, y] = SPOOK['sheet2']
    return im


def others():
    for n in range(4):
        im = shade_ghost(paint(original('ghost/g%d' % n), [box(SHEET)], SPOOK['line']))
        save_strip('ghost/g%d' % n, holes(im, SPOOK['red'], 9, SPOOK['line']))
    for name in ('left0', 'left1', 'fall_left'):
        im = paint(original('mummy/' + name), [box(WRAP)], BONE['wrap1'], gaps=True)
        px = im.load()
        top = 12 if name.startswith('fall') else 8
        for y in range(top):
            for x in range(im.width):
                if px[x, y] == BONE['wrap1'] and 12 < x < 21 and y in (top - 5, top - 4):
                    px[x, y] = BONE['eye']
        save_strip('mummy/' + name, im)
        save_strip('mummy/' + name.replace('left', 'right'), mirror(im))
    pop = ramp(BONE, 'pop1', 'pop1', 'pop1')
    save_strip('mummy/gone', paint(original('mummy/gone'), [box(pop), box(ramp(BONE, 'pop2', 'pop2', 'pop2'), 6, 12, 17, 19)], BONE['eye']))
    for n in range(4):
        im = paint(original('bat/b%d' % n), [box(BAT)], FUR['line'])
        save_strip('bat/b%d' % n, holes(im, FUR['eye'], 99, FUR['line']))
        im = paint(original('rat/r%d' % n), [box(RAT), box(ramp(FUR, 'pink', 'pink', 'rat3'), y0=6)], FUR['line'])
        save_strip('rat/r%d' % n, im)
    for n in range(7):
        save_strip('drop/d%d' % n, paint(original('drop/d%d' % n), [box(ACID)], SPOOK['acid3']))
    for n in range(8):
        save_strip('lizard/l%d' % n, paint(original('lizard/l%d' % n), [box(LIZ)], SPOOK['red']))
    for name in ('left0', 'left1', 'left2', 'right0', 'right1', 'right2', 'climb0', 'climb1'):
        im = paint(original('skeleton/' + name), [box(BONES)], BONE['line'], gaps=True)
        px = im.load()
        for y in range(3 if name[0] != 'c' else 0, 0, -1):
            for x in range(13, 19):
                if px[x, y] == BONE['line']:
                    px[x, y] = BONE['eye']
        save_strip('skeleton/' + name, im)
    flash = [box(ramp(FRED, 'hat2', 'hat3', 'white'))]
    for name in ('left_walk', 'right_walk', 'left', 'right'):
        left = name.startswith('left')
        hand = [box(SKIN), box(GUN, y0=6, y1=8), box(ramp(FRED, 'shirt3', 'hat3', 'white'), 0 if left else 16, 0, 7 if left else 23, 15)]
        im = paint(original('shot/' + name), hand, FRED['line'])
        # What it replaces of Fred, from his second character on, goes dark.
        px = im.load()
        for body in {'left': ['left0'], 'right': ['right0'], 'left_walk': ['left1', 'left2'], 'right_walk': ['right1', 'right2']}[name]:
            under = original('fred/' + body).load()
            for y in range(16):
                for x in range(16):
                    if under[x if left else x + 16, y + 8] and px[x + 8 if left else x, y] == CLEAR:
                        px[x + 8 if left else x, y] = FRED['line']
        save_strip('shot/' + name, im)
    save_strip('shot/bullet', paint(original('shot/bullet'), flash, FRED['line']))
    puff = ramp(FUR, 'puff1', 'puff2', 'puff3')
    for n in range(3):
        save_strip('puff/p%d' % n, paint(original('puff/p%d' % n), [box(puff)], FUR['spark']))


def items():
    gold = ramp(GOLD, 'gold1', 'gold2', 'gold4')
    paper = ramp(GOLD, 'pap1', 'pap2', 'pap3')
    jade = ramp(GEM, 'jade1', 'jade2', 'jade3')
    glass = ramp(GEM, 'glass1', 'glass2', 'glass3')
    brass = ramp(GEM, 'brass1', 'brass2', 'brass3')
    potion = ramp(GEM, 'pot1', 'pot2', 'pot2')
    lead = ramp(GEM, 'lead', 'glass3', 'glass3')
    spec = {
        'map': ([box(paper)], GOLD['red']),
        'potion': ([box(potion), box(glass, y1=8), box(brass, y1=4)], GEM['glass3']),
        'bust': ([box(jade)], GEM['line']),
        'relief': ([box(gold, 2, 2, 13, 13), box(paper, y1=1), box(paper, y0=14), box(paper, x1=1), box(paper, x0=13)], GOLD['blue1']),
        'cartridge': ([box(brass), box(lead, y1=5)], GEM['line']),
        'figure': ([box(gold)], GOLD['line']),
        'mask': ([box(gold)], GOLD['blue2']),
        'ankh': ([box(gold)], GOLD['line']),
    }
    for name, (regions, line) in spec.items():
        im = original('item/' + name)
        out = paint(im, regions, line)
        if name in ('relief', 'mask'):          # nothing shows through these
            px, src = out.load(), im.load()
            for y in range(16):
                row = [x for x in range(16) if src[x, y]]
                for x in range(row[0], row[-1]) if row else ():
                    if not src[x, y]:
                        px[x, y] = line
        save_strip('item/' + name, out)


def scenes():
    leaves = [box(SHIRT), box(HAT, y1=10), box(SKIN, x0=8, y0=8, y1=16), box(HAT, x0=20, y0=0, y1=5), box(LEGS, x0=8, y0=26, x1=19, y1=32),
              box(SHOE, y0=33), box(HAT, x1=4, y0=28), box(SKIN, x1=6, y0=23, y1=27), box(ramp(FRED, 'white', 'white', 'white'), x0=22, y0=14, y1=19)]
    save_strip('scene/leaves', paint(original('scene/leaves'), leaves, FRED['line']))
    cross = ramp(FRAME, 's3', 's4', 's6')
    earth = ramp(FRAME, 's2', 's3', 's5')
    save_strip('scene/grave', paint(original('scene/grave'), [box(cross), box(earth, y0=15)], FRAME['s1']))


if __name__ == '__main__':
    freds()
    others()
    items()
    scenes()
