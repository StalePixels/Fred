#!/usr/bin/env python3
"""Compares the rules with the original, pass by pass.

usage: run.py [NAME ...]      the games of GAMES, or all
FRED_ROMS is a folder with MAME's ROM set `spectrum`. PINESY is the emulator, when
it is not in its usual place. Logs go to build/test/rules/.
"""
import os, re, subprocess, sys, tempfile, zipfile
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'test', 'rules')
TAP = os.path.join(ROOT, 'original', 'FRED.TAP')
PINESY = os.environ.get('PINESY', '/Applications/Pinesy.app/Contents/MacOS/Pinesy')
# name: seeds, row, level, passes, player
GAMES = {
    'one': ('0x0123,0x0456,0x1abc', 0, 1, 900, 0),
    'items': ('0x1c05,0x0999', 1, 2, 900, 1),
    'keys': ('0x0777', 2, 3, 900, 2),
    'shots': ('0x1234,0x0042', 3, 4, 900, 1),
    'busy': ('0x0f0f,0x1717', 4, 5, 900, 1),
    'last': ('0x05a5,0x1e1e', 5, 6, 900, 0),
    'bones': ('0x1357,0x0246', 5, 6, 900, 1),
    'hunt': ('0x0c11,0x0a0a', 5, 6, 900, 4),
    'stand': ('0x0be0', 4, 5, 900, 3),
}


def rom():
    roms = os.environ.get('FRED_ROMS') or sys.exit('FRED_ROMS: the folder that has the spectrum ROM set of MAME')
    path = os.path.join(OUT, 'spectrum.rom')
    with zipfile.ZipFile(os.path.join(roms, 'spectrum.zip')) as z:
        with open(path, 'wb') as f:
            f.write(z.read('spectrum.rom'))
    return roms, path


def run(name, sound='', snap=''):
    seeds, row, level, passes, player = GAMES[name]
    ours, theirs, keys = (os.path.join(OUT, name + e) for e in ('.ours', '.orig', '.keys'))
    with open(ours, 'w') as f:
        subprocess.run([os.path.join(OUT, 'host'), os.path.join(OUT, 'spectrum.rom'), TAP, keys, seeds, str(row), str(level),
                        str(passes), str(player)], stdout=f, check=True)
    with tempfile.TemporaryDirectory(dir=OUT) as w:
        env = dict(os.environ, FRED_TAP=TAP, FRED_LOG=theirs, FRED_KEYS=keys, FRED_SEEDS=seeds, FRED_ROW=str(row), FRED_LEVEL=str(level),
                   FRED_PASSES=str(passes), FRED_SOUND=sound, FRED_SNAP=snap, SDL_VIDEODRIVER='dummy')
        subprocess.run(['timeout', '-k', '5', '100', PINESY, '--', 'spectrum', '-rompath', os.environ['FRED_ROMS'], '-video', 'none',
                        '-sound', 'none', '-nothrottle', '-skip_gameinfo', '-noplugins', '-autoboot_script', os.path.join(HERE, 'original.lua'),
                        '-autoboot_delay', '0', '-cfg_directory', w, '-nvram_directory', w,
                        '-snapshot_directory', os.path.join(OUT, name + '.snap')], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    a = [l.split(' ', 1)[0] if l.startswith('OUT') else re.sub(r'\s+', '', l) for l in open(ours) if l[0] not in 'VW']
    b = [re.sub(r'\s+', '', l) for l in open(theirs) if l[0] in 'LPNOD' and not l.startswith('O ')]
    a = [l.strip() for l in a]
    for i, (x, y) in enumerate(zip(a, b)):
        if x != y:
            return '%s: line %d\n ours %s\n orig %s\n before %s' % (name, i, x[:900], y[:900], a[max(i - 2, 0)][:100])
    if len(a) != len(b):
        return '%s: %d lines, the original has %d. Last %s' % (name, len(a), len(b), (b or [''])[-1][:80])
    return '%s: the same in %d passes, %d levels, end %s' % (name, sum(l[0] == 'P' for l in a), sum(l[0] == 'L' for l in a), a[-1][:4])


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    rom()
    src = [os.path.join(ROOT, 'src', 'rules', n) for n in ('rules.c', 'move.c', 'maze.c', 'state.c')]
    subprocess.run(['cc', '-O1', '-g', '-Wall', '-Wno-parentheses', '-fsanitize=address,undefined', '-I', os.path.join(ROOT, 'src'), os.path.join(HERE, 'host.c'), *src,
                    '-o', os.path.join(OUT, 'host')], check=True)
    with ThreadPoolExecutor(4) as pool:
        results = list(pool.map(run, sys.argv[1:] or GAMES))
    print('\n'.join(results))
    sys.exit(any('the same' not in r for r in results))
