#!/usr/bin/env python3
"""Plays scenes on the Next and makes a sheet of pictures of each.

usage: scenes.py [-r] [NAME ...]    -r the release build. All scenes with no name

`start` checks by itself that Layer 2 has the loading screen. In `download` the
original is not on the card, and the program gets it from the server, so this one
needs a network and runs at real speed. All but `start` are to look at, in
build/test/scene-NAME.png. FRED_HARNESS is the folder of pinesy-harness.
"""
import concurrent.futures
import os
import subprocess
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
WORK = os.path.join(ROOT, 'build', 'test')
HARNESS = os.environ.get('FRED_HARNESS') or sys.exit('FRED_HARNESS is not set: the folder of pinesy-harness')
BUILD = os.path.join(ROOT, 'build', 'release' if '-r' in sys.argv else 'debug')
GO = [(13, '2'), (13.8, '4')]


def near(t, kind):
    """An item where Fred is."""
    return ['%s %s' % (t, p) for p in ('items 2 %d' % kind, 'items 0 fred:0:1:1', 'items 1 fred:1:1:3', 'fred 8 5')]


def dead(t):
    """One hit, by the first ghost, and it is over."""
    return ['%s %s' % (t, p) for p in ('score 2 7', 'score 3 5', 'fred 8 0', 'fred 9 1', 'things 842 fred:0:1:1', 'things 843 fred:1:1:1')]


# keys (time, key), seconds, times of pictures, pokes
SCENES = {
    'start': ([], 11, [8.5, 9.5, 10.5], []),
    'download': ([], 24, [9, 10, 12, 23], []),
    'menu': ([(13, '2'), (14, '3'), (15.5, 'o'), (16.3, 'k'), (17.1, 'z'), (17.9, 'x'), (18.7, 'm')], 40,
             [12.5, 14.8, 16, 19.2, 21, 31, 33, 39], []),
    'out': (GO + [(17, 'r')], 34, [15, 17.1, 17.5, 18, 18.6, 19, 20, 24, 28, 30, 31, 33], ['15 treasures 0 3']),
    'dead': (GO + [(31, '1'), (32, '{ENTER}'), (33, '2'), (34, '{ENTER}'), (35, '{ENTER}')], 48,
             [16.3, 17, 17.6, 18.2, 19, 21, 30, 32.5, 34.5, 37, 40, 47], dead('16')),
    'after': (GO + [(17, 'r'), (31, '2'), (32, '05'), (33.5, '40'), (35, '03'), (36.5, '50'), (38, '30'), (39.5, '01'), (41, '02'), (42.5, '09')], 48,
              [30, 31.6, 34, 38, 43, 45, 45.5, 46, 47], ['15.5 level 0 6']),
    'map': (GO, 21, [15, 16.5, 17.5, 18.5, 19, 20], near('16', 0) + near('17.2', 3) + near('18.2', 1)),
    'top': (GO + [(16, 'q'), (18, 'w')], 21, [15, 16.5, 17.5, 18.5, 20], []),
    'play': (GO + [(16, 'w'), (17, 'w'), (18, 'w'), (19, 'r'), (20.5, 'q'), (22, 't')], 26, [14.6, 15, 16.2, 17.2, 18.2, 19.1, 19.4, 20.7, 22.2, 22.5, 24, 25.5], []),
}
names = [a for a in sys.argv[1:] if a != '-r'] or list(SCENES)


def run(name):
    keys, seconds, times, pokes = SCENES[name]
    scn = os.path.join(WORK, 'scene-%s.scn' % name)
    lines = ['put %s/Fred.nex /fred/Fred.nex' % BUILD]
    if name != 'download':
        lines.append('put %s/original/FRED.TAP /fred/FRED.TAP' % ROOT)
    lines += ['autostart .cd "/fred"', 'autostart .nexload Fred.nex', 'keytiming 0.3 0.1 0.1']
    if name != 'download':
        lines += ['no-network', 'mame -nothrottle']
    lines += ['key %s %s' % k for k in keys] + ['seconds %s' % seconds, 'snap ' + ' '.join(map(str, times))]
    with open(scn, 'w') as f:
        f.write('\n'.join(lines) + '\n')
    env = dict(os.environ, FRED_MAP=os.path.join(BUILD, 'tmp', 'Fred.map'), FRED_POKES=';'.join(pokes), FRED_TOP='1' if name in ('out', 'after', 'top') else '',
               FRED_LOADING=os.path.join(WORK, 'loading.bin') if name == 'start' else '',
               PINESY_HARNESS_PROBE=os.path.join(HERE, 'poke.lua'))
    if name == 'start' and os.path.exists(env['FRED_LOADING']):
        os.remove(env['FRED_LOADING'])
    r = subprocess.run([os.path.join(HARNESS, 'run.py'), scn], env=env, stdout=subprocess.PIPE, text=True)
    folder = [x.split()[-1] for x in r.stdout.splitlines() if x.startswith('run dir')][0]
    shots = sorted(x for x in os.listdir(os.path.join(folder, 'snap')) if x.endswith('.png'))
    sheet = Image.new('RGB', (4 * 516, (len(shots) + 3) // 4 * 400))
    for n, shot in enumerate(shots):
        im = Image.open(os.path.join(folder, 'snap', shot)).convert('RGB').crop((90, 40, 620, 246))
        sheet.paste(im.resize((512, 396), Image.NEAREST), (n % 4 * 516, n // 4 * 400))
    out = os.path.join(WORK, 'scene-%s.png' % name)
    sheet.save(out)
    if name == 'start':
        want = Image.open(os.path.join(ROOT, 'art', 'loading', 'screen.png')).tobytes()
        got = open(env['FRED_LOADING'], 'rb').read() if os.path.exists(env['FRED_LOADING']) else b''
        return got == want, 'start: Layer 2 %s the loading screen' % ('is' if got == want else 'is not')
    return r.returncode == 0, '%s: %s %s' % (name, out, folder)


os.makedirs(WORK, exist_ok=True)
with concurrent.futures.ThreadPoolExecutor(4) as pool:
    results = list(pool.map(run, names))
for ok, text in results:
    print(('ok    ' if ok else 'FAIL  ') + text)
sys.exit(not all(ok for ok, _ in results))
