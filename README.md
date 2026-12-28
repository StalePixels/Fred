# Fred

The maze game from Indescomp, in the English version of Quicksilva, as a program of its own for the ZX Spectrum Next. It is the same game, with the same rules, speed and controls. The pictures have 256 colours, the maze scrolls by pixels, everything that moves is a hardware sprite, and each video frame shows a new picture.

Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/out.png" width="256" height="192" alt="Fred on the rope that leads out of the pyramid"> <img src="docs/screenshots/maze.png" width="256" height="192" alt="Fred between a mummy and a ghost"> <img src="docs/screenshots/shot.png" width="256" height="192" alt="Fred shoots at a skeleton">

You need the original game as `FRED.TAP`. The program reads its levels, texts and pictures from that file, and has none of them itself. You must own the original or be allowed to use it.

## Get the game

The game is on SPUN, the Next's package manager: [Fred Enhancer](https://spun.nextbestnetwork.com/catalogue/hunnq9). On a Next with SPUN:

```
.spun get hunnq9
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/hunnq9/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/fred](https://www.stalepixels.com/dev/spooge/fred/).

## Play

Put `Fred.nex` in a folder on the SD card and start it from the NextZXOS Browser. If `FRED.TAP` is not in the same folder, the program downloads it once, over WiFi.

Fred is at the bottom of a pyramid, in a random maze. The mazes are those of the original when the card has `C:/machines/next/48.rom`, which NextZXOS puts there. Without that file they are other ones. Find the rope at the top that leads out. Take the treasures on the way, and keep away from everything that moves.

The menu:

| Key | |
|---|---|
| 1 | Kempston joystick |
| 2 | the keys below |
| 3 | keys of your own: up, down, left, right, fire |
| 4 | play |

| | Key | |
|---|---|---|
| Up | R | jump, or climb a rope |
| Down | E | climb down |
| Left, right | Q, W | walk, or jump off a rope |
| Fire | T | shoot |

To hold a rope, stand in front of it and jump. Fred jumps over holes by himself. A shot makes a ghost turn round, and stops mummies, vampires and skeletons. Nothing stops rats, chameleons and acid drops.

The panel shows, from the top, your bullets, the level, and how deep you are. An item with a map draws the maze around you.

After level 6 the game asks whether you go on (1), or set the numbers of the creatures yourself (2). For a high score, choose your letters with 1 and 2, and press ENTER for each.

## Build

You need Docker, git, make and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

```
make            build/debug/Fred.nex
make release    build/release/Fred.nex
```

`make -j6 release` is much faster. The build does not need the original. The tools for the pictures and the tests do: put `FRED.TAP` in `original/`.

- [AGENTS.md](AGENTS.md): how the program works.
- [docs/map.md](docs/map.md): where everything is in the original, and its rules.
- [gfx/README.md](gfx/README.md): the pictures and their masks.
- [test/README.md](test/README.md): the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
