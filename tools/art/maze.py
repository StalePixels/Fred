#!/usr/bin/env python3
"""Paints the cells of the maze: art/maze. Writes src/view/back.bin, the back wall
of the corridors: 4 x 5 characters of 4 bits a pixel, drawn here from nothing."""
import os

from look import CLEAR, ROOT, ROPE, SAND, SKY, STONE, new, original, save_strip

W, H = 32, 40


def back(x, y):
    """The back wall: rows of large blocks, hardly lighter than their joints."""
    row = y // 10
    bx, by = (x + (8 if row & 1 else 0)) % 16, y % 10
    if by == 9 or bx == 15:
        return 'b0'
    if (by == 0 or bx == 0) and (x * 7 + y * 3) % 5 < 2:
        return 'b2'
    return 'b1'


def stone(id_):
    """A dark pixel of the joints, which reach the edge, is the joint. The others are
    cracks. A stone is light above and at its left, and dark below and at its right."""
    src = original(id_)
    px = src.load()
    joints, todo = set(), [(x, y) for x in range(W) for y in range(H) if (x in (0, W - 1) or y in (0, H - 1)) and not px[x, y]]
    while todo:
        x, y = todo.pop()
        if (x, y) in joints:
            continue
        joints.add((x, y))
        for a, b in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if 0 <= a < W and 0 <= b < H and not px[a, b]:
                todo.append((a, b))
    out = new(W, H, STONE['joint'])
    o = out.load()

    def gap(x, y):
        return (x, y) in joints

    for y in range(H):
        for x in range(W):
            if gap(x, y):
                continue
            if not px[x, y]:
                o[x, y] = STONE['s1']
            elif gap(x, y - 1) or gap(x - 1, y):
                o[x, y] = STONE['s5']
            elif gap(x, y + 1) or gap(x + 1, y):
                o[x, y] = STONE['s1']
            elif gap(x, y + 2) or gap(x + 2, y) or gap(x + 1, y + 1):
                o[x, y] = STONE['s2']
            elif gap(x, y - 2) or gap(x - 2, y):
                o[x, y] = STONE['s4']
            else:
                near = any(0 <= x + a < W and 0 <= y + b < H and not px[x + a, y + b] and not gap(x + a, y + b) for a, b in ((-1, -1), (-1, 0), (0, -1)))
                o[x, y] = STONE['s4'] if near else STONE['s3']
    save_strip(id_, out)


def rope(id_):
    px = original(id_).load()
    out = new(W, H)
    o = out.load()
    for y in range(H):
        ink = [x for x in range(W) if px[x, y]]
        for x in range(W):
            if px[x, y]:
                o[x, y] = ROPE['light'] if x == ink[0] and len(ink) > 1 else ROPE['mid']
            elif x and px[x - 1, y]:
                o[x, y] = ROPE['dark']
            else:
                o[x, y] = ROPE[back(x, y)]
    save_strip(id_, out)


def night(x, y):
    return 'n0' if y < 14 else 'n1' if y < 28 else 'n2'


def sky(id_, night_only):
    px = original(id_).load()
    out = new(W, H)
    o = out.load()
    for y in range(H):
        for x in range(W):
            if px[x, y]:
                if night_only:
                    o[x, y] = SKY['star' if (x + y) & 1 else 'dim']
                else:
                    o[x, y] = SKY['light' if not (y and px[x, y - 1]) else 'mid' if x & 1 else 'dark'] if 2 <= y <= 5 else SKY['light' if y & 1 else 'mid']
            else:
                o[x, y] = SKY['n1'] if night_only or y > 5 else SKY['n1']
    save_strip(id_, out)


def sand(id_):
    px = original(id_).load()
    out = new(W, H)
    o = out.load()
    for y in range(H):
        for x in range(W):
            if not px[x, y]:
                o[x, y] = SAND['s1']
            elif not px[x, y - 1 if y else H - 1]:
                o[x, y] = SAND['s4']
            else:
                o[x, y] = SAND['s2' if (x // 3 + y // 2 * 5) % 7 < 3 else 's3']
    save_strip(id_, out)


if __name__ == '__main__':
    for n in (1, 2, 3):
        stone('maze/stone%d' % n)
    for name in ('rope', 'rope_top', 'rope_end'):
        rope('maze/' + name)
    sky('maze/sky', True)
    sky('maze/exit', False)
    sand('maze/sand')
    data = bytearray()
    for n in range(20):
        for y in range(8):
            for x in range(0, 8, 2):
                a, b = (STONE[back(n % 4 * 8 + x + k, n // 4 * 8 + y)] & 15 for k in (0, 1))
                data.append(a << 4 | b)
    with open(os.path.join(ROOT, 'src', 'view', 'back.bin'), 'wb') as f:
        f.write(data)
