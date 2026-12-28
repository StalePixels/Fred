#!/usr/bin/env python3
"""build/art/GROUP.png: the original beside the finished pictures, 6 times larger.

usage: sheet.py GROUP ...
"""
import glob
import json
import os
import sys

from PIL import Image

from look import ART, ROOT, original, stone_set

ITEMS = {i['id']: i for i in json.load(open(os.path.join(ROOT, 'tools', 'map', 'map.json')))}


def finished(id_):
    im = Image.open(os.path.join(ART, id_ + '.png'))
    it = ITEMS[id_]
    if it['kind'] != 'tiles':
        return im
    out = Image.new('P', (it['width'] * 8, it['height'] * 8))
    out.putpalette(im.getpalette())
    for n in range(it['width'] * it['height']):
        out.paste(im.crop((0, n * 8, 8, n * 8 + 8)), (n % it['width'] * 8, n // it['width'] * 8))
    return out


def rgb(im, back=(20, 28, 40)):
    a = im.convert('RGB')
    mask = Image.frombytes('L', im.size, bytes(255 if v == 227 else 0 for v in im.tobytes()))
    a.paste(back, (0, 0, *im.size), mask)
    return a


if __name__ == '__main__':
    os.makedirs(os.path.join(ROOT, 'build', 'art'), exist_ok=True)
    for group in sys.argv[1:]:
        ids = [i for i in ITEMS if any(i.startswith(g + '/') for g in group.split('+')) and os.path.exists(os.path.join(ART, i + '.png'))]
        pairs = [(original(i).convert('RGB'), rgb(finished(i))) for i in ids]
        w = max(p[0].width for p in pairs) + 2
        h = max(p[0].height for p in pairs) + 2
        per = max(1, min(len(pairs), 220 // w))
        out = Image.new('RGB', (w * per, h * 2 * ((len(pairs) + per - 1) // per)), (90, 0, 90))
        for n, (a, b) in enumerate(pairs):
            x, y = n % per * w, n // per * 2 * h
            out.paste(a, (x, y))
            out.paste(b, (x, y + h))
        out.resize((out.width * 6, out.height * 6), 0).save(os.path.join(ROOT, 'build', 'art', group.replace('+', '_') + '.png'))
