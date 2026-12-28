#!/usr/bin/env python3
"""Writes map.json, every part of the original, and gfx/pictures.json from it.

Code is an item for each run that dis.py reaches from the start.
"""
import json
import os
import re

import dis
from orig import BASE, DATA, OFFSET, ROOT, SIZE, SRC

HERE = os.path.dirname(os.path.abspath(__file__))
items = []


def add(id_, kind, address, length, **more):
    items.append(dict({'id': id_, 'kind': kind, 'pieces': [{'file': 1, 'offset': SRC[address], 'length': length}],
                       'address': '0x%04X' % address}, **more))


def file_item(id_, offset, length, kind='tape'):
    items.append({'id': id_, 'kind': kind, 'pieces': [{'file': 1, 'offset': offset, 'length': length}]})


def tiles(id_, first, w, h, used_by):
    """w x h characters, one after the other, from the row at the top."""
    add(id_, 'tiles', 0x9400 + 8 * first, 8 * w * h, width=w, height=h, first=first, used_by=used_by)


file_item('tape/header1', 0, 21)
file_item('tape/loader_start', 21, 3)
file_item('tape/loader', 24, 426, 'basic')
file_item('tape/loader_end', 450, 1)
file_item('tape/header2', 451, 21)
file_item('tape/game_start', 472, 3)
file_item('tape/game_end', OFFSET + SIZE, 1)
add('loading/screen', 'screen', 0x4000, 6912, used_by='the loader')
add('left/system', 'left', 0x5B00, 0x500, used_by='nothing: the printer buffer, system variables and BASIC of the machine that saved the tape')

# The characters of the maze and of what moves in it.
for n, (id_, w, h, by) in enumerate([
        ('maze/rope', 4, 5, 'cell 5'), ('maze/rope_top', 4, 5, 'cell 4'), ('maze/rope_end', 4, 5, 'cell 6'),
        ('maze/stone1', 4, 5, 'cell 1, and column 32'), ('maze/stone2', 4, 5, 'cell 2'), ('maze/stone3', 4, 5, 'cell 3'),
        ('maze/sky', 4, 5, 'above the maze'), ('maze/sand', 4, 5, 'beside and below the maze')]):
    tiles(id_, 20 * n, w, h, by)
for n, name in enumerate(('left0', 'left1', 'left2', 'right0', 'right1', 'right2', 'rope_r0', 'rope_r1', 'rope_l0', 'rope_l1')):
    tiles('fred/' + name, 0xA0 + 16 * n, 4, 4, 'picture %d of Fred' % (10 + n))
for n in range(4):
    tiles('rat/r%d' % n, 0x140 + 2 * n, 2, 1, 'bits 0 and 1 of the state')
for n in range(7):
    tiles('drop/d%d' % n, 0x148 + 2 * n, 2, 1, 'bits 0 to 2 of the state')
for n in range(4):
    tiles('ghost/g%d' % n, 0x156 + 12 * n, 3, 4, 'bit 7 of the state, and twice bit 0')
for n, name in enumerate(('left0', 'left1', 'fall_left', 'right0', 'right1', 'fall_right', 'gone')):
    tiles('mummy/' + name, 0x186 + 12 * n, 3, 4, 'bits 5 to 7 of the cell')
for n in range(4):
    tiles('bat/b%d' % n, 0x1DA + 6 * n, 3, 2, 'bit 7 of the state, and twice bit 0')
for n in range(8):
    tiles('lizard/l%d' % n, 0x1F2 + 2 * n, 1, 2, 'bits 0 to 2 of the state')
for n, name in enumerate(('left0', 'left1', 'left2', 'right0', 'right1', 'right2', 'climb0', 'climb1')):
    tiles('skeleton/' + name, 0x202 + 16 * n, 4, 4, 'its picture')
for n, name in enumerate(('left_walk', 'right_walk', 'left', 'right')):
    tiles('shot/' + name, 0x282 + 6 * n, 3, 2, 'the flash of the gun')
tiles('shot/bullet', 0x29A, 3, 2, 'the bullet')
for n in range(3):
    tiles('puff/p%d' % n, 0x2A0 + 6 * n, 3, 2, 'the step of a puff')
for n, name in enumerate(('map', 'potion', 'bust', 'relief', 'cartridge', 'figure', 'mask', 'ankh')):
    tiles('item/' + name, 0x2B2 + 4 * n, 2, 2, 'item %d' % n)
tiles('maze/exit', 0x2D2, 4, 5, 'above the rope at the way out')
tiles('scene/leaves', 0x2E6, 4, 5, 'the end of a level')
tiles('scene/grave', 0x38A, 3, 3, 'the end of a game')

add('best/title', 'bitmap', 0x800C, 640, width_bytes=32, height=20, used_by='0x603B: the best of today, from line 20')
add('best/graves', 'bitmap', 0x8342, 2080, width_bytes=32, height=65, used_by='0x6188: from line 64')
add('best/inks', 'attributes', 0x82F6, 4, used_by='0x6161: four colours')
add('best/colours', 'attributes', 0x82FA, 72, used_by='0x6161: two bits for each cell, from row 8')
add('panel/udg', 'glyphs', 0x8B62, 168, width_bytes=1, height=8, count=21, used_by='0x60B0: 144 is A to C of a name; three signs of the panel; ten digits; the bar')
add('best/names', 'names', 0x8000, 12, used_by='0x6085: four names of three letters')
add('best/scores', 'digits', 0x8C0A, 24, used_by='0x60BD: four scores of six digits')
add('best/tune', 'tune', 0x828C, 0x82F6 - 0x828C, used_by='0x6128')
add('sound/out', 'tune2', 0xAFFF, 76, used_by='0x7B85: the way out')

for name, a, n, by in (
        ('colour', 0x6542, 7, 'printed in each pass'), ('ammo', 0x65BD, 10, 'the bullets'), ('level', 0x65C7, 10, 'the level'),
        ('depth', 0x65D1, 10, 'the row'), ('over', 0x7C22, 16, 'the end'), ('keys', 0x7D97, 66, 'new keys'), ('ok', 0x7DD9, 8, 'a key was taken'),
        ('name', 0x7ED9, 111, 'the name for the table'), ('panel', 0x8C26, 128, 'the panel'), ('bonus', 0xABD0, 100, 'the way out'),
        ('at_treasures', 0xAFE9, 3, 'the way out'), ('at_bonus', 0xAFEC, 3, 'the way out'), ('zeros', 0xAFEF, 3, 'the way out'),
        ('blue', 0xAFF2, 2, 'the way out'), ('menu', 0xB098, 390, 'the menu'), ('own', 0xB599, 208, 'the questions, 26 bytes each'),
        ('own_title', 0xB702, 54, 'above the questions'), ('choice', 0xB798, 141, 'after level 6')):
    add('text/' + name, 'text', a, n, used_by=by)

add('level/table', 'levels', 0xAC35, 144, used_by='0xAF3C: 6 levels, 8 counts and 8 distances each')
add('level/last', 'left', 0xAC35 + 144, 1, used_by='nothing')
add('level/cage', 'cells', 0x8E49, 12, used_by='0x8E29: the cage, rows 40 to 42')
add('maze/first', 'words', 0x64D3, 14, used_by='0x6460: the first character of each cell value')
add('fred/under', 'words', 0x6518, 32, used_by='the characters that Fred covers')

STATE = [  # variables that are data on the tape, and bytes that nothing reads
    (0x607D, 1), (0x615E, 3), (0x628D, 3), (0x62D0, 3), (0x638B, 6), (0x6436, 12), (0x6513, 5), (0x65BA, 3), (0x65DB, 6),
    (0x6628, 3), (0x6647, 4), (0x68DF, 11), (0x6D8A, 10), (0x6FB9, 1), (0x7648, 5), (0x7658, 2), (0x7663, 1), (0x79BF, 1),
    (0x7ABA, 1), (0x7D56, 20), (0x7E59, 1), (0x7ED8, 1), (0x7F48, 2), (0x8CAB, 22), (0x90D7, 1), (0x91CF, 3), (0x91FE, 5), (0x93A2, 1),
    (0xAFE8, 1), (0xAFF4, 1), (0xAFFE, 1), (0xB593, 6), (0xB669, 2)]
for a, n in STATE:
    add('state/%04x' % a, 'state', a, n)
UNUSED = [  # code that nothing calls, bytes between the parts, and the end
    (0x6000, 16), (0x61A3, 17), (0x6225, 2), (0x6351, 58), (0x6549, 32), (0x6579, 16), (0x65AA, 16),
    (0x7F8F, 113), (0x8C22, 4), (0x8CA6, 5), (0x8CEA, 5), (0x8DDA, 15), (0x93CC, 52), (0xAC34, 1),
    (0xB04B, 5), (0xB21E, 2), (0xB226, 394), (0xB4C7, 21), (0xB738, 96), (0xB825, 9)]
for a, n in UNUSED:
    add('unused/%04x' % a, 'left', a, n)

taken = set()
for it in items:
    for p in it['pieces']:
        taken |= set(range(p['offset'], p['offset'] + p['length']))
code, _, _ = dis.trace(dis.entries())
run = None
for pc in sorted(code) + [None]:
    if run and (pc is None or pc != run[1]):
        add('code/%04x' % run[0], 'code', run[0], run[1] - run[0])
        run = None
    if pc is not None:
        run = [run[0] if run else pc, pc + code[pc][0]]

items.sort(key=lambda i: i['pieces'][0]['offset'])
with open(os.path.join(HERE, 'map.json'), 'w') as f:
    f.write('[\n' + ',\n'.join(json.dumps(i) for i in items) + '\n]\n')

# --- gfx/pictures.json ---
SETS = {'maze': ['common', 'stone1'], 'scene': ['common'], 'best': ['best']}
pictures = []
for it in items:
    group = it['id'].split('/')[0]
    if it['kind'] == 'tiles':
        pictures.append({'id': it['id'], 'region': 'game', 'address': it['address'], 'kind': 'bitmap', 'width_bytes': 1,
                         'height': it['pieces'][0]['length'], 'sets': SETS.get(group, ['common'])})
    elif it['kind'] == 'bitmap':
        pictures.append({'id': it['id'], 'region': 'game', 'address': it['address'], 'kind': 'bitmap', 'width_bytes': it['width_bytes'],
                         'height': it['height'], 'sets': SETS[group]})
    elif it['id'] == 'panel/udg':
        pictures.append({'id': it['id'], 'region': 'game', 'address': it['address'], 'kind': 'bitmap', 'width_bytes': 1, 'height': 168,
                         'sets': ['common']})
data = [{'id': re.sub(r'\W', '_', i['id']), 'region': 'game', 'address': i['address'], 'length': i['pieces'][0]['length']}
        for i in items if i['kind'] in ('text', 'tune', 'tune2', 'levels', 'attributes', 'names') or i['id'] == 'best/colours']
names = []
for p in pictures:
    g = p['id'].split('/')[0]
    if g not in names:
        names.append(g)
table = {
    'regions': [{'name': 'game', 'page': 48, 'first': '0x4000', 'pieces': [{'file': 1, 'offset': OFFSET, 'length': SIZE}]}],
    'groups': [{'name': 'game', 'region': 'game', 'page': 52, 'pages': 12, 'pictures': names}],
    'sets': [{'name': 'common', 'first': 0, 'count': 128}] + [{'name': 'stone%d' % n, 'first': 128, 'count': 64} for n in range(1, 7)] +
            [{'name': 'letters', 'first': 192, 'count': 32}, {'name': 'best', 'first': 0, 'count': 256}],
    'pictures': pictures, 'data': data}
with open(os.path.join(ROOT, 'gfx', 'pictures.json'), 'w') as f:
    body = json.dumps(table)
    for k in ('"regions"', '"groups"', '"sets"', '"pictures": [{', '"data"'):
        body = body.replace(k, '\n ' + k)
    f.write(body.replace('}, {', '},\n  {') + '\n')
