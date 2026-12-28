"""All the colours, and how a picture is read and written.

A colour is (red, green, blue), 0 to 7. Sprites and the maze have 4 bits for a
pixel, so each 8 x 8 or 16 x 16 pixels stay in one group of 16 indexes. Entry 3
of a group is the transparent one: no picture uses it.
"""
import os

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
ART = os.path.join(ROOT, 'art')
CLEAR = 227
GAP = None


def group(first, colours):
    """Puts up to 15 colours in a group, over the gap at 3."""
    names, at = {}, 0
    for name, c in colours:
        if at == 3:
            at += 1
        COMMON[first + at] = c
        names[name] = first + at
        at += 1
    assert at <= 16, first
    return names


COMMON = {}
UI = group(0, [('black', (0, 0, 0)), ('g1', (1, 1, 1)), ('g2', (2, 2, 2)), ('g3', (3, 3, 3)), ('g4', (4, 4, 4)), ('g5', (5, 5, 5)),
               ('g6', (6, 6, 6)), ('white', (7, 7, 7)), ('red', (7, 1, 1)), ('dred', (3, 0, 0)), ('gold', (7, 6, 1)), ('amber', (6, 4, 0)),
               ('green', (2, 6, 2)), ('blue', (1, 2, 4)), ('dblue', (0, 1, 2))])
FRED = group(16, [('line', (1, 1, 1)), ('skin1', (5, 3, 2)), ('skin2', (7, 5, 3)), ('hat1', (4, 2, 1)), ('hat2', (6, 4, 1)), ('hat3', (7, 6, 3)),
                  ('shirt1', (4, 0, 0)), ('shirt2', (6, 1, 1)), ('shirt3', (7, 3, 2)), ('leg1', (1, 2, 4)), ('leg2', (2, 4, 6)),
                  ('shoe1', (3, 2, 1)), ('shoe2', (5, 3, 1)), ('white', (7, 7, 7)), ('gun', (4, 5, 5))])
FUR = group(32, [('line', (1, 0, 1)), ('bat1', (2, 0, 3)), ('bat2', (4, 1, 5)), ('bat3', (6, 3, 7)), ('rat1', (3, 2, 2)), ('rat2', (5, 3, 3)),
                 ('rat3', (6, 5, 4)), ('pink', (7, 4, 5)), ('eye', (7, 7, 1)), ('puff1', (3, 3, 4)), ('puff2', (5, 5, 6)), ('puff3', (7, 7, 7)),
                 ('spark', (7, 5, 0)), ('red', (7, 1, 0))])
SPOOK = group(48, [('line', (0, 1, 2)), ('sheet1', (2, 3, 5)), ('sheet2', (4, 5, 7)), ('sheet3', (6, 7, 7)), ('acid1', (1, 4, 0)), ('acid2', (3, 6, 0)),
                   ('acid3', (6, 7, 3)), ('liz1', (0, 3, 1)), ('liz2', (1, 5, 1)), ('liz3', (4, 7, 2)), ('red', (7, 0, 0)), ('white', (7, 7, 7))])
BONE = group(64, [('line', (1, 1, 0)), ('bone1', (4, 4, 3)), ('bone2', (6, 6, 5)), ('bone3', (7, 7, 6)), ('wrap1', (3, 2, 1)), ('wrap2', (5, 4, 2)),
                  ('wrap3', (6, 6, 3)), ('eye', (7, 1, 0)), ('pop1', (7, 4, 0)), ('pop2', (7, 7, 1))])
GOLD = group(80, [('line', (2, 1, 0)), ('gold1', (4, 2, 0)), ('gold2', (6, 4, 0)), ('gold3', (7, 6, 1)), ('gold4', (7, 7, 4)), ('blue1', (0, 1, 4)),
                  ('blue2', (1, 3, 7)), ('red', (6, 1, 0)), ('pap1', (4, 3, 2)), ('pap2', (6, 5, 3)), ('pap3', (7, 7, 5))])
GEM = group(96, [('line', (0, 1, 1)), ('glass1', (1, 3, 4)), ('glass2', (3, 5, 6)), ('glass3', (6, 7, 7)), ('pot1', (5, 0, 3)), ('pot2', (7, 2, 5)),
                 ('jade1', (0, 3, 2)), ('jade2', (1, 5, 4)), ('jade3', (4, 7, 6)), ('brass1', (4, 2, 0)), ('brass2', (6, 4, 1)), ('brass3', (7, 6, 3)),
                 ('lead', (4, 4, 5))])
FRAME = group(112, [('d', (1, 1, 0)), ('s1', (2, 1, 0)), ('s2', (3, 2, 1)), ('s3', (4, 3, 1)), ('s4', (5, 4, 2)), ('s5', (6, 5, 3)), ('s6', (7, 6, 4)),
                    ('blue1', (0, 1, 3)), ('blue2', (0, 2, 5)), ('blue3', (2, 4, 7)), ('red1', (3, 0, 0)), ('red2', (6, 1, 0)), ('gold', (7, 5, 0))])

# The stone of each level: from the joint to the light. The back wall is dark, of
# the same colour.
STONES = [
    [(0, 1, 1), (0, 2, 2), (1, 3, 4), (1, 4, 5), (2, 5, 6), (4, 7, 7)],
    [(1, 1, 0), (2, 1, 0), (4, 3, 1), (5, 4, 2), (6, 5, 2), (7, 7, 4)],
    [(1, 0, 0), (2, 1, 0), (4, 2, 1), (5, 3, 2), (6, 4, 3), (7, 6, 4)],
    [(0, 1, 0), (1, 2, 1), (2, 3, 1), (3, 4, 2), (4, 5, 3), (6, 7, 4)],
    [(1, 0, 1), (1, 1, 2), (3, 2, 4), (4, 3, 5), (5, 4, 6), (7, 6, 7)],
    [(1, 1, 1), (2, 2, 2), (3, 3, 3), (4, 4, 4), (5, 5, 5), (7, 7, 7)],
]
BACKS = [
    [(0, 0, 1), (0, 1, 1), (0, 1, 2)], [(1, 0, 0), (2, 1, 0), (3, 1, 0)], [(1, 0, 0), (2, 0, 0), (3, 1, 1)],
    [(0, 0, 0), (0, 1, 0), (1, 1, 0)], [(0, 0, 1), (1, 0, 1), (1, 0, 2)], [(0, 0, 0), (1, 1, 1), (1, 1, 2)],
]
STONE = {'joint': 128, 's1': 129, 's2': 130, 's3': 132, 's4': 133, 's5': 134, 'b0': 135, 'b1': 136, 'b2': 137}
ROPE = {'b0': 144, 'b1': 145, 'b2': 146, 'dark': 148, 'mid': 149, 'light': 150}
SAND = {'d': 160, 's1': 161, 's2': 162, 's3': 164, 's4': 165}
SKY = {'n0': 176, 'n1': 177, 'n2': 178, 'star': 180, 'dim': 181, 'dark': 182, 'mid': 183, 'light': 184}


# The letters: a colour for each of their 8 rows. Layer 2 only, in every screen.
LETTERS = {}
for first, ramp in ((192, [(7, 7, 6), (7, 7, 4), (7, 7, 2), (7, 6, 1), (7, 5, 0), (7, 4, 0), (6, 3, 0), (5, 2, 0)]),        # gold
                    (200, [(7, 7, 7), (7, 7, 7), (6, 7, 7), (6, 6, 7), (5, 6, 7), (5, 5, 7), (4, 5, 7), (3, 4, 6)]),        # white
                    (208, [(6, 7, 7), (5, 7, 7), (3, 7, 7), (2, 6, 7), (1, 6, 7), (1, 5, 7), (0, 4, 6), (0, 3, 5)]),        # blue
                    (216, [(7, 7, 4), (7, 6, 3), (7, 5, 2), (7, 4, 1), (7, 3, 1), (7, 2, 0), (6, 1, 0), (5, 0, 0)])):       # fire
    for row, c in enumerate(ramp):
        LETTERS[first + row] = c


def stone_set(level):
    out = {}
    for name, c in zip(('joint', 's1', 's2', 's3', 's4', 's5'), STONES[level]):
        out[STONE[name]] = c
    for name, c in zip(('b0', 'b1', 'b2'), BACKS[level]):
        out[STONE[name]] = out[ROPE[name]] = c
    out.update({ROPE['dark']: (3, 2, 0), ROPE['mid']: (5, 4, 1), ROPE['light']: (7, 6, 3)})
    out.update({SAND['d']: (3, 2, 0), SAND['s1']: (5, 3, 1), SAND['s2']: (6, 4, 1), SAND['s3']: (6, 5, 2), SAND['s4']: (7, 6, 3)})
    out.update({SKY['n0']: (0, 0, 1), SKY['n1']: (0, 0, 2), SKY['n2']: (1, 0, 2), SKY['star']: (7, 7, 6), SKY['dim']: (3, 3, 5),
                SKY['dark']: (3, 2, 0), SKY['mid']: (5, 4, 1), SKY['light']: (7, 6, 3)})
    return out


def palette(*sets):
    out = [(0, 0, 0)] * 256
    for s in sets:
        for i, c in s.items():
            out[i] = c
    out[CLEAR] = (7, 0, 7)
    return [v * 255 // 7 for c in out for v in c]


PLAY = palette(COMMON, stone_set(0), LETTERS)


def original(id_):
    """The original's picture, as rows of True where it has ink. Strips of
    characters are put together to `w` characters."""
    return Image.open(os.path.join(ROOT, 'build', 'map', id_ + '.png')).convert('L').point(lambda v: v and 255)


def new(w, h, colour=CLEAR, pal=PLAY):
    im = Image.new('P', (w, h), colour)
    im.putpalette(pal)
    return im


def save(id_, im):
    path = os.path.join(ART, id_ + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)


def save_strip(id_, im):
    """Characters one under the other, as the original stores them."""
    w, h = im.width // 8, im.height // 8
    out = new(8, 8 * w * h, pal=im.getpalette())
    for n in range(w * h):
        x, y = n % w * 8, n // w * 8
        out.paste(im.crop((x, y, x + 8, y + 8)), (0, n * 8))
    save(id_, out)
