# Fred

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/Fred.nex`. `make release` builds `build/release/Fred.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How this game works

Read `docs/map.md` first: it has the rules of the original, and the names in the code are those of the map.

| Path | What it is |
|---|---|
| `src/main.c` | the order of the scenes, and the time |
| `src/rules/` | the rules, bank `rules` (16): `rules.c` a pass, `move.c` how each kind moves, `maze.c` a new level. `state.c` has their state, for the view too |
| `src/view/` | bank `view` (17): `view.c` the maze, the sprites and the colours, `panel.c` the panel, `menu.c` the menus, `text.c` characters on Layer 2 |
| `src/sys.c` | main memory: the interrupt, and bytes of the original and of the ROM |
| `src/sound.c`, `src/keys.c` | main memory: the sound, the keys |
| `src/game.h` | the pages, and the calls between the parts |
| `src/bank.h` | the arrays at 0x2000, and arrays in a bank |
| `tools/map/` | the map: `items.py` writes `map.json` and `gfx/pictures.json`, `check.py` decodes it, `dis.py` lists the original's code to `build/map/` |
| `tools/art/` | the programs that paint. `look.py` has all colours. `all.sh` runs everything, from the map to the masks. `sheet.py` shows a group beside the original |

### The rules

`src/rules/` is portable C. It never draws, and needs only `random_byte` from outside, so `test/rules/` can compile it on another computer and compare it with the original at every pass. A pass has two halves, `pass_play` and `pass_end`, because the original draws its picture between them.

The original finds out what touches what from the words of its picture. `things_lay` has the same result without a picture: it goes through the things in the order in which the original draws them, and keeps which characters of Fred and of the bullet each one covers.

The faults of the original are kept, with a comment at each. `docs/map.md` lists those that a player can see.

### Time

`pass_time` says how long the original takes for a pass, and `sound_time` how long its sound stops it, both in 1/256 of a frame of the original. `picture` in `main.c` shows a picture in each video frame and lets that time go by. Everything goes from its last place to the new one in that time.

A pass is made during the one before it: the rules in one frame, `view_pass` in the next. `view_flip` then lets it show. `pass_end` and the panel have a frame each at the start of the pass. Together they do not fit in one frame.

### The picture

- **The tilemap has the maze**, 40 x 32 tiles of 4 bits a pixel, behind a clip window of 192 x 176 pixels. It is a ring: `world_put` writes only the row or the column that comes into view, and the hardware scrolls. A cell of the maze is 4 x 5 tiles. The tiles are at 0x4000, the map is at 0x6000.
- **Layer 2 has the frame and the panel**, and the menus. The order is sprites, tilemap, Layer 2.
- **Sprites**: `sprites_cut` cuts all pictures in tiles of 16 x 16 with 4 bits a pixel at the start. Pattern memory is a cache of them. A tile goes in a place that this picture and the last one do not use. The interrupt sends the attributes, 5 bytes for each sprite, and the scroll, so both change together.
- **The colours**: 0 to 127 are common, in groups of 16 for the 4-bit pictures. 128 to 191 are the stones, and each level has its own. Index 3 of each group is the transparent one. The sprite palette has Fred in one colour at 192, for when he is hurt. All palettes are read from the card once, in `view_start`. The menus have the set `best`. On Layer 2, 192 to 223 are the set `letters` in every screen: four ramps, with a colour for each of the 8 rows of a letter (`RAMP_*` in `view.h`).
- **The name FRED** in the menu is a part of the loading screen. `logo_keep` takes it from Layer 2 right after the start-up, and gives it the gold of the menus. A change of the indexes 25 to 40 in `tools/art/screens.py` changes it too.
- **The end and the way out** are drawn on Layer 2 while the maze covers it. `view_clear` then shows them.
- The night behind the menus, the frame and the back wall of the corridors are this game's own. `tools/art/` draws them, and they are in bank `view`.

### The sound

`tone_next` gives the tones of a sound, as the period and the cycles of the ROM's beeper. `sound_fill` turns them into a level for each video line, in a ring. The frame interrupt writes a frame of levels into the copper's list, and the copper writes one to the DAC at each line. In a tune, the next note starts when `sound_making` is 0, not when it is silent: about a frame of the last note is then still to be heard, so there is no gap.

### Memory

MMU2 and MMU3 are windows. A function maps what it uses and does not put it back. `orig8` and `rom8` change MMU3. `rom_load` in `main.c` reads the ROM of a 48K Spectrum from `C:/machines/next/48.rom`, or takes the Next's ROM 3 when that file cannot be read. No byte of it may be in the NEX. The interrupt uses neither. After the start-up nothing is read from the card, so page 43 is in MMU1, where the ROM was: a call that needs the ROM or a file cannot work then. Main memory has room for the stack only because of that page.

Put an array of a bank behind a pointer, with `BANK_ARRAY` or `BANK_TABLE` of `src/bank.h`, at file level.
