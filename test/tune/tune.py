#!/usr/bin/env python3
"""Compares the long sounds on the Next with the speaker of the original.

usage: tune.py [-r] [NAME ...]     -r the release build. best, out, end and key

best is the tune of the best scores, out that of the way out, end the six tones at
the end of a game, key the beep of the menu. Each time that the speaker goes on must
be at the same time from the start of the sound, and it must be on as long in all.
FRED_ROMS and FRED_HARNESS as for the other tests. No sound card is used.
"""
import concurrent.futures
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
WORK = os.path.join(ROOT, 'build', 'test', 'tune')
BUILD = os.path.join(ROOT, 'build', 'release' if '-r' in sys.argv else 'debug')
PINESY = os.environ.get('PINESY', '/Applications/Pinesy.app/Contents/MacOS/Pinesy')
LINE, REST, FRAME = 224, 0x40, 312
# when to listen from, seconds, more keys
NEXT = {'best': (15, 40, []), 'out': (16, 32, [(13.8, '4'), (17, 'r')]), 'end': (16, 27, [(13.8, '4')]), 'key': (12.5, 15, [])}


def original(name):
    log = os.path.join(WORK, name + '.orig')
    with tempfile.TemporaryDirectory(dir=WORK) as w:
        env = dict(os.environ, FRED_TAP=os.path.join(ROOT, 'original', 'FRED.TAP'), FRED_LOG=log, FRED_TUNE=name, SDL_VIDEODRIVER='dummy')
        subprocess.run(['timeout', '-k', '5', '100', PINESY, '--', 'spectrum', '-rompath', os.environ['FRED_ROMS'], '-video', 'none', '-sound',
                        'none', '-nothrottle', '-skip_gameinfo', '-noplugins', '-seconds_to_run', '40', '-autoboot_script',
                        os.path.join(HERE, 'original.lua'), '-autoboot_delay', '0', '-cfg_directory', w, '-nvram_directory', w],
                       env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    e = [(int(l.split()[1]), float(l.split()[2]) * 3.5e6 / LINE) for l in open(log) if l[0] == 'O']
    e = e[1:] if e and not e[0][0] else e
    on = sum(b[1] - a[1] for a, b in zip(e, e[1:]) if a[0])
    return [t - e[0][1] for v, t in e if v], on


def ours(name):
    start, seconds, keys = NEXT[name]
    waves, scn = os.path.join(WORK, name + '.waves'), os.path.join(WORK, 'tune-%s.scn' % name)
    if os.path.exists(waves):
        os.remove(waves)
    with open(scn, 'w') as f:
        f.write('put %s/Fred.nex /fred/Fred.nex\nput %s/original/FRED.TAP /fred/FRED.TAP\nautostart .cd "/fred"\nautostart .nexload Fred.nex\n'
                'keytiming 0.3 0.1 0.1\nno-network\nmame -nothrottle\nkey 13 2\n' % (BUILD, ROOT))
        f.write(''.join('key %s %s\n' % k for k in keys) + 'seconds %d\n' % seconds)
    env = dict(os.environ, FRED_MAP=os.path.join(BUILD, 'tmp', 'Fred.map'), FRED_WAVES=waves, FRED_TUNE=name, FRED_FROM=str(start),
               FRED_TOP='1' if name == 'out' else '', PINESY_HARNESS_PROBE=os.path.join(HERE, 'next.lua'))
    subprocess.run([os.path.join(os.environ['FRED_HARNESS'], 'run.py'), scn], env=env, stdout=subprocess.DEVNULL)
    # What the DAC gets: a frame of samples at each interrupt, and silence when there are none.
    line, ring = [], []
    for l in open(waves):
        if l[0] != 'F':
            ring.append(int(l) - REST)
            continue
        line += ring[:FRAME] + [0] * (FRAME - len(ring[:FRAME]))
        ring = ring[FRAME:]
    return line


def rises(line):
    """Where the level goes up, to a part of a line."""
    out, last = [], 0
    for i, v in enumerate(line):
        if v > last and last < 56 <= max(v, line[i + 1] if i + 1 < len(line) else 0) and (not out or i - out[-1] > 3):
            out.append(i + 1 - v / 112 if last == 0 else i - last / 112)
        last = v
    return out


def run(name):
    want, on = original(name)
    line = ours(name)
    # The sounds of play before a long one are short: take the last run of the right length.
    got = rises(line)
    best = None
    for s in range(max(0, len(got) - len(want)) + 1):
        part = got[s:s + len(want)]
        if len(part) == len(want):
            off = max(abs(p - part[0] - w) for p, w in zip(part, want))
            if best is None or off < best[0]:
                best = (off, s)
    if best is None:
        return False, '%s: %d times on, the original %d' % (name, len(got), len(want))
    off, s = best
    a = int(got[s])
    b = int(got[s + len(want) - 1]) + 40
    mine = sum(line[a:b]) / 112
    # A tone waits for the next frame at most where the original draws: 1 frame.
    limit = 320 * (6 if name == 'end' else 1) if name != 'key' else 3
    ok = off < limit and abs(mine - on) < 2 + 0.01 * on
    return ok, '%s: %d times on, %.3f s; at most %.1f ms from the original; on for %.0f lines, the original %.0f' % (
        name, len(want), (got[s + len(want) - 1] - got[s]) * LINE / 3.5e6, off * LINE / 3500, mine, on)


if __name__ == '__main__':
    os.makedirs(WORK, exist_ok=True)
    with concurrent.futures.ThreadPoolExecutor(2) as pool:
        results = list(pool.map(run, [a for a in sys.argv[1:] if a[0] != '-'] or list(NEXT)))
    for ok, text in results:
        print(('ok    ' if ok else 'FAIL  ') + text)
    sys.exit(not all(ok for ok, _ in results))
