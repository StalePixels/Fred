# Tests

They read the memory of the running program and compare it. `FRED_HARNESS` is the folder of pinesy-harness, which starts NextZXOS from a copy of an SD card image in MAME. `FRED_ROMS` is a folder with MAME's ROM set `spectrum`. `PINESY` is the emulator for the original, when it is not in its usual place. The original must be in `original/`. Python needs Pillow.

Build first. `-r` tests the release build. Without it, the tests take the debug build.

| Test | Needs | What it compares |
|---|---|---|
| `test/rules/run.py` | ROMS | `src/rules/`, compiled for this computer, with the original in a 48K Spectrum: the maze, and the whole state at each pass of the games in `GAMES` |
| `test/next/lockstep.py` | HARNESS, and the logs of `run.py` | the same rules on the Next with those on this computer, and the time with the original's. It counts the frames with no new picture |
| `test/next/view.py` | HARNESS, the logs of `run.py`, `art/` and `build/map/` | sprite memory and the tilemap with the finished pictures, pixel by pixel, at the end of every tenth pass |
| `test/next/sound.py` | both | the samples of each pass with the times of the original's speaker |
| `test/tune/tune.py` | both | the tunes of the best scores and of the way out, the tones at the end of a game, and the beep of the menu, with the original's speaker |
| `test/next/scenes.py` | HARNESS | Layer 2 at the start with the loading screen. The other scenes are sheets of pictures to look at: the download, the menus, the way out, the end, and what comes after level 6 |

`lockstep.py -60` runs with the video at 60 Hz. `lockstep.py -w` keeps things of every kind around Fred, more than the game ever has, and compares nothing.

`host.c` plays a game with one of four players, and writes the keys. The original and the Next get the same keys. The random numbers are bytes of the Spectrum's ROM. The program reads it from the card, and `lockstep.py` compares it.

`tools/map/check.py` and `tools/masks.py png` make `build/map/` and `art/` again.

After a change, run the tests of what changed: the rules need `run.py` and `lockstep.py`, the drawing `view.py` and `lockstep.py -w`, the sound `sound.py` and `tune.py`. No test needs a sound card.
