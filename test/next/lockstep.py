#!/usr/bin/env python3
"""Compares the rules on the Next with those of test/rules/run.py, pass by pass, and
the time of the passes with the original's. It also counts the frames that have no
new picture.

usage: lockstep.py [-r] [-60] [-w] [NAME ...]   the games of run.py, or all
  -r   the release build
  -60  the video at 60 Hz
  -norom  the card has no good 48.rom: the program takes the Next's own and plays.
       Compares nothing else
  -w   the busiest scene: things of every kind stay around Fred. Compares nothing
Run test/rules/run.py first: this reads its keys and logs. FRED_HARNESS is the
folder of pinesy-harness.
"""
import concurrent.futures
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'test', 'rules'))
from run import GAMES, OUT  # noqa: E402
HARNESS = os.environ.get('FRED_HARNESS') or sys.exit('FRED_HARNESS is not set: the folder of pinesy-harness')
BUILD = os.path.join(ROOT, 'build', 'release' if '-r' in sys.argv else 'debug')
WORST, SIXTY, NO_ROM = '-w' in sys.argv, '-60' in sys.argv, '-norom' in sys.argv
PASSES = 150 if WORST else 300


def times(path):
    return [float(l.split()[1]) for l in open(path) if l.startswith('T ')]


def run(name):
    seeds, row, level, passes, _ = GAMES[name]
    tag = name + ('-worst' if WORST else '') + ('-60' if SIXTY else '') + ('-norom' if NO_ROM else '')
    log, scn = (os.path.join(OUT, tag + e) for e in ('.next', '.scn'))
    ours = [re.sub(r'\s+', '', l) for l in open(os.path.join(OUT, name + '.ours')) if l[0] in 'LP']
    n = min(PASSES, sum(l[0] == 'P' for l in ours) - 1)
    with open(scn, 'w') as f:
        f.write('put %s/Fred.nex /fred/Fred.nex\nput %s/original/FRED.TAP /fred/FRED.TAP\nautostart .cd "/fred"\n'
                'autostart .nexload Fred.nex\nno-network\nmame -nothrottle\nkeytiming 0.1 0.1 0.1\nkey 13 4\nseconds %d\n' % (BUILD, ROOT, 18 + n // 3))
    if os.path.exists(log):
        os.remove(log)
    if NO_ROM:
        with open(scn + '.rom', 'w') as f:
            f.write('short')
        with open(scn, 'a') as f:
            f.write('put %s.rom /machines/next/48.rom\n' % scn)
    env = dict(os.environ, FRED_MAP=os.path.join(BUILD, 'tmp', 'Fred.map'), FRED_OUT=log, FRED_KEYS=os.path.join(OUT, name + '.keys'),
               FRED_SEEDS=seeds, FRED_ROW=str(row), FRED_LEVEL=str(level), FRED_PASSES=str(n), FRED_ROM=os.path.join(OUT, 'spectrum.rom'), FRED_60='1' if SIXTY else '',
               PINESY_HARNESS_PROBE=os.path.join(HERE, 'lockstep.lua'))
    if WORST:
        env['FRED_WORST'] = '1'
    subprocess.run([os.path.join(HARNESS, 'run.py'), scn], env=env, stdout=subprocess.DEVNULL)
    if not os.path.exists(log):
        return False, name + ': the emulator did not run'
    lines = open(log).read().splitlines()
    end = lines[-1] if lines and lines[-1].startswith('END') else 'no end'
    if WORST:
        return end != 'no end', '%s: %s' % (name, end[4:])
    if NO_ROM:
        ok = 'ROM another' in lines and end != 'no end'
        return ok, '%s: %s; %s' % (name, next(l for l in lines if l.startswith('ROM')), end[4:])
    if 'ROM the same' not in lines:
        return False, name + ': the ROM is not that of a Spectrum'
    high, low = next([int(v) for v in l.split()[1:]] for l in lines if l.startswith('SEED'))
    if low > 127 or high != low - 4 & 31:
        return False, '%s: %d, %d is not a start of the original' % (name, high, low)
    got = [re.sub(r'\s+', '', l) for l in lines if l[0] in 'LP']
    for i, (a, b) in enumerate(zip(got, ours)):
        if a != b:
            return False, '%s: line %d\n next %s\n host %s' % (name, i, a[:400], b[:400])
    t, o = times(log), times(os.path.join(OUT, name + '.orig'))
    k = min(len(t), len(o)) - 1
    first = next((i for i, l in enumerate([x for x in got if x[0] in 'LP'][1:]) if l[0] == 'L'), k)     # in one level
    k = min(k, first - 1)
    # The game counts video frames, and those of the Next can be a little longer than
    # those of the Spectrum: it depends on its video mode. So a frame is 1/50 or 1/60.
    frame = float(re.search(r'of ([\d.]+) ms', end).group(1)) if end != 'no end' else 20
    spent = (t[k] - t[0]) / frame * (19.968 * 5 / 6 if SIXTY else 19.968)
    ratio = spent / (o[k] - o[0])
    return end != 'no end' and abs(ratio - 1) < 0.02, '%s: the same in %d passes; %.1f s, the original %.1f s; %s' % (
        name, len(got), spent, o[k] - o[0], end[4:])


names = [a for a in sys.argv[1:] if a[0] != '-'] or list(GAMES)
with concurrent.futures.ThreadPoolExecutor(4) as pool:
    results = list(pool.map(run, names))
for ok, text in results:
    print(('ok    ' if ok else 'FAIL  ') + text)
sys.exit(not all(ok for ok, _ in results))
