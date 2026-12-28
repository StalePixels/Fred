#!/usr/bin/env python3
"""Decodes every item of map.json and writes pictures and texts to build/map/.

It stops when an item is outside the file or over another one, when a text or a
tune does not end where its item ends, and when a cell value leads to no picture.
Then it lists the bytes of the tape that are in no item.
"""
import json
import os
import sys

from PIL import Image

from orig import DATA, MEM, OFFSET, OUT, SRC

HERE = os.path.dirname(os.path.abspath(__file__))
ITEMS = json.load(open(os.path.join(HERE, 'map.json')))
INKS = [(0, 0, 0), (0, 0, 255), (255, 0, 0), (255, 0, 255), (0, 255, 0), (0, 255, 255), (255, 255, 0), (255, 255, 255)]
owner = {}


def fail(it, why):
    sys.exit('%s: %s' % (it['id'], why))


def data(it):
    p = it['pieces'][0]
    if p['offset'] < 0 or p['offset'] + p['length'] > len(DATA):
        fail(it, 'outside the file')
    return DATA[p['offset']:p['offset'] + p['length']]


def bits(im, x, y, byte):
    for k in range(8):
        im.putpixel((x + k, y), 255 if byte >> (7 - k) & 1 else 0)


def picture(it):
    d = data(it)
    if it['kind'] == 'screen':
        im = Image.new('RGB', (256, 192))
        for y in range(192):
            for x in range(256):
                b = d[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - (x & 7)) & 1
                a = d[6144 + (y >> 3) * 32 + (x >> 3)]
                im.putpixel((x, y), INKS[a & 7 if b else a >> 3 & 7])
        return im
    if it['kind'] == 'tiles':
        w, h = it['width'], it['height']
        if len(d) != 8 * w * h or int(it['address'], 16) != 0x9400 + 8 * it['first']:
            fail(it, 'the size or the place')
        im = Image.new('L', (8 * w, 8 * h))
        for n, b in enumerate(d):
            bits(im, n // 8 % w * 8, n // 8 // w * 8 + n % 8, b)
        return im
    w = it['width_bytes']
    im = Image.new('L', (8 * w, len(d) // w))
    for n, b in enumerate(d):
        bits(im, n % w * 8, n // w, b)
    return im


def text(it):
    d, n, s = data(it), 0, ''
    while n < len(d):
        c = d[n]
        k = {16: 1, 17: 1, 18: 1, 19: 1, 20: 1, 21: 1, 22: 2, 23: 2}.get(c, 0)
        if n + k >= len(d) + (0 if k else 1):
            fail(it, 'a control code at the end')
        s += '{%s}' % ' '.join(map(str, d[n:n + k + 1])) if k or c < 32 or c > 127 else chr(c)
        n += k + 1
    return s


texts = []
tiles = {}
for it in ITEMS:
    for p in it['pieces']:
        for o in range(p['offset'], p['offset'] + p['length']):
            if o in owner:
                fail(it, 'over ' + owner[o])
            owner[o] = it['id']
    d = data(it)
    if 'address' in it and SRC[int(it['address'], 16)] != it['pieces'][0]['offset']:
        fail(it, 'the address and the offset do not agree')
    if it['kind'] in ('tiles', 'screen', 'bitmap', 'glyphs'):
        path = os.path.join(OUT, it['id'] + '.png')
        os.makedirs(os.path.dirname(path), exist_ok=True)
        picture(it).save(path)
        if it['kind'] == 'tiles':
            tiles[it['first']] = it['id']
    elif it['kind'] == 'text':
        texts.append('%s: %s' % (it['id'], text(it)))
    elif it['kind'] == 'tune':
        n = 0
        while d[n]:
            texts.append('%s: %d times, %d cycles, period %d' % (it['id'], d[n], d[n + 1] | d[n + 2] << 8, d[n + 3] | d[n + 4] << 8))
            n += 5
        if n + 1 != len(d):
            fail(it, 'the end')
    elif it['kind'] == 'tune2':
        if len(d) % 4:
            fail(it, 'the length')
    elif it['kind'] == 'words':
        for n in range(0, len(d), 2):
            first = (d[n] | d[n + 1] << 8) & 0x1FFF
            if it['id'] == 'maze/first' and n and first not in tiles and first not in [i['first'] for i in ITEMS if i['kind'] == 'tiles']:
                fail(it, 'no picture starts at character %d' % first)
with open(os.path.join(OUT, 'texts.txt'), 'w') as f:
    f.write('\n'.join(texts) + '\n')
free, start = [], None
for o in range(len(DATA) + 1):
    if o < len(DATA) and o not in owner:
        start = o if start is None else start
    elif start is not None:
        free.append((start, o - start))
        start = None
print(len(ITEMS), 'items decoded')
for o, n in free:
    a = 0x4000 + o - OFFSET
    print('in no item: %d:%d  %04x-%04x  %s' % (o, n, a, a + n - 1, DATA[o:o + min(n, 24)].hex(' ')))
