#!/usr/bin/env python3
"""Compares the sound of each pass on the Next with the speaker of the original.

usage: sound.py [-r] [NAME ...]    games of test/rules/run.py; four with none

Both play the same game. For each pass with a sound, the times when the original
switches its speaker give a length and a time that it is on, and the samples of the
program must have the same. FRED_ROMS and FRED_HARNESS as for the other tests.
"""
import collections
import concurrent.futures
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'test', 'rules'))
import run as rules  # noqa: E402
HARNESS = os.environ.get('FRED_HARNESS') or sys.exit('FRED_HARNESS is not set: the folder of pinesy-harness')
BUILD = os.path.join(ROOT, 'build', 'release' if '-r' in sys.argv else 'debug')
LINE, REST, PASSES = 224 / 3.5e6, 0x40, 240


def original(name):
    """For each pass: the noise, and (level, time) of each change while the sound runs."""
    n, noise, edges, on = -1, {}, collections.defaultdict(list), False
    for l in open(os.path.join(rules.OUT, name + '.orig')):
        w = l.split()
        if w[0] == 'P':
            n = int(w[1])
        elif w[0] == 'N':
            noise[n], on = int(w[1], 16), True
        elif w[0] == 'e':
            on = False
        elif w[0] == 'O' and on and (not edges[n] or edges[n][-1][0] != int(w[1])):
            edges[n].append((int(w[1]), float(w[2])))
    return noise, edges


def run(name):
    seeds, row, level, passes, player = rules.GAMES[name]
    text = rules.run(name, sound='1')
    if 'the same' not in text:
        return False, text
    noise, edges = original(name)
    scn, waves = (os.path.join(rules.OUT, name + e) for e in ('-sound.scn', '.waves'))
    with open(scn, 'w') as f:
        f.write('put %s/Fred.nex /fred/Fred.nex\nput %s/original/FRED.TAP /fred/FRED.TAP\nautostart .cd "/fred"\n'
                'autostart .nexload Fred.nex\nno-network\nmame -nothrottle\nkeytiming 0.1 0.1 0.1\nkey 13 4\nseconds %d\n' % (BUILD, ROOT, 16 + PASSES // 4))
    if os.path.exists(waves):
        os.remove(waves)
    env = dict(os.environ, FRED_MAP=os.path.join(BUILD, 'tmp', 'Fred.map'), FRED_OUT=waves + '.next', FRED_KEYS=os.path.join(rules.OUT, name + '.keys'),
               FRED_SEEDS=seeds, FRED_ROW=str(row), FRED_LEVEL=str(level), FRED_PASSES=str(passes), FRED_ROM=os.path.join(rules.OUT, 'spectrum.rom'),
               FRED_WAVES=waves, FRED_LOCKSTEP=os.path.join(HERE, 'lockstep.lua'), PINESY_HARNESS_PROBE=os.path.join(HERE, 'sound.lua'))
    subprocess.run([os.path.join(HARNESS, 'run.py'), scn], env=env, stdout=subprocess.DEVNULL)
    if not os.path.exists(waves):
        return False, name + ': the emulator did not run'
    ours = {int(w[1]): bytes.fromhex(w[2]) if len(w) > 2 else b'' for w in (x.split() for x in open(waves))}
    bad, kinds = [], collections.Counter()
    for n in sorted(ours):
        if n < 0 or n not in noise:
            continue
        e, w = edges.get(n, []), ours[n]
        if not noise[n] or not e:
            if w:
                bad.append('pass %d: a sound, and the original has none' % n)
            continue
        kinds[noise[n] & -noise[n]] += 1
        # From the first "on" to the last "off", and the short time after a tone.
        e = e[1:] if not e[0][0] else e
        length = (e[-1][1] - e[0][1]) / LINE + 2
        on = sum(b[1] - a[1] for a, b in zip(e, e[1:]) if a[0] == 1) / LINE
        got = sum(v - REST for v in w) * 2 / 224
        if abs(len(w) - length) > 3 + 0.02 * length or abs(got - on) > 2 + 0.02 * on:
            bad.append('pass %d, noise %d: %d lines, on for %.0f; the original %.0f and %.0f' % (n, noise[n], len(w), got, length, on))
    return not bad and sum(kinds.values()) > 20, '%s: %d passes, sounds %s. %d differ. %s' % (name, len(ours), dict(kinds), len(bad), '; '.join(bad[:5]))


if __name__ == '__main__':
    os.makedirs(rules.OUT, exist_ok=True)
    names = [a for a in sys.argv[1:] if a[0] != '-'] or ['one', 'items', 'shots', 'keys']
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        results = list(pool.map(run, names))
    for ok, text in results:
        print(('ok    ' if ok else 'FAIL  ') + text)
    sys.exit(not all(ok for ok, _ in results))
