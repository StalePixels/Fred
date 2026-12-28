# The original: FRED.TAP

The map of the tape, and the rules of the game. Addresses are those of the Spectrum's memory while the game runs. `tools/map/map.json` has every part with its place in the file, and `tools/map/check.py` decodes them all.

## The tape

| Place | What |
|---|---|
| `0:21` | the header of `FREDLOADER`, a BASIC program that starts at line 10 |
| `21:430` | the program: it draws a few lines of text, then LOAD "" CODE |
| `451:21` | the header of `FRED`, code for 0x4000 |
| `472:30770` | the block. Its data is `475:30766`, for 0x4000 to 0xB82D |

The offset in the file is 475 + (address - 0x4000). Nothing is packed or scrambled. The first 6912 bytes are the loading screen. The block then goes over the system variables of the machine, and has in them a BASIC line that is running: it goes on with RANDOMIZE USR 30285. So the game starts at 0x764D, with the stack at 0xDEA8.

This is the English version, from Quicksilva. The Spanish one, from Indescomp, has the same bytes at the same addresses, but for the texts and some pixels of the loading screen.

From 0x5B00 to 0x5FFF is what was in the memory of the machine that saved the tape. The game does not use it.

## The memory

| Address | What |
|---|---|
| 0x6000 to 0x7F8E, 0x8CC1 to 0x93CB, 0xACC6 to 0xB725 | code, with its variables between the routines |
| 0x8000 to 0x8CC0 | the screen of the best scores, its tune, the signs of the panel |
| 0x9400 to 0xABCF | the characters of the maze and of everything in it |
| 0xAC35 | the table of levels |
| 0xB098, 0xB599, 0xB702, 0xB798, 0x7D97, 0x7ED9 and others | texts, printed by the ROM with its control codes |
| 0xBC00 to 0xD2D6 | what moves, and the items: made for each level |
| 0xE000 to 0xE41F | the maze, 32 x 33 bytes |
| 0xE500 to 0xE543 | the cage |
| 0xECC0 to 0xF43F | the picture of the maze around Fred: 32 x 30 words |

## The pictures

All pictures are rows of characters of 8 x 8 pixels, 8 bytes each, one after the other from the left of the top row. Character n is at 0x9400 + 8n. A word in the picture of the maze names one: bits 0 to 12 are n, and bits 13 to 15 are the ink, on black paper and bright.

| First | Size | How many | What | Ink |
|---|---|---|---|---|
| 0x000 | 4 x 5 | 1 | rope | 6 |
| 0x014 | 4 x 5 | 1 | top of a rope | 6 |
| 0x028 | 4 x 5 | 1 | end of a rope | 6 |
| 0x03C | 4 x 5 | 3 | stones | 5 |
| 0x078 | 4 x 5 | 1 | sky | 7 |
| 0x08C | 4 x 5 | 1 | sand | 6 |
| 0x0A0 | 4 x 4 | 10 | Fred: 3 to the left, 3 to the right, 2 and 2 on a rope | 6, or 2 when hurt |
| 0x140 | 2 x 1 | 4 | rat: 2 to the right, 2 to the left | 3 |
| 0x148 | 2 x 1 | 7 | drop of acid | 4 |
| 0x156 | 3 x 4 | 4 | ghost | 7 |
| 0x186 | 3 x 4 | 7 | mummy: 2 to the left, it falls, 2 to the right, it falls, it is gone | 7 |
| 0x1DA | 3 x 2 | 4 | bat | 3 |
| 0x1F2 | 1 x 2 | 8 | lizard | 4 |
| 0x202 | 4 x 4 | 8 | skeleton: 3 to the left, 3 to the right, 2 that climb | 7 |
| 0x282 | 3 x 2 | 4 | flash of the gun | 6 |
| 0x29A | 3 x 2 | 1 | bullet | 6 |
| 0x2A0 | 3 x 2 | 3 | puff | 5 |
| 0x2B2 | 2 x 2 | 8 | items | 5 |
| 0x2D2 | 4 x 5 | 1 | the way out | 6 |
| 0x2E6 | 4 x 5 | 1 | Fred leaves | 6 |
| 0x38A | 3 x 3 | 1 | a grave | 6 |

The pictures to the right are those to the left, mirrored. A thing is drawn over whole characters, with its black.

The screen of the best scores has two bitmaps of 32 bytes a row: 20 rows at 0x800C, and 65 at 0x8342. 0x82FA has two bits for each cell of its rows 8 to 16, which choose one of four attributes at 0x82F6. The user-defined graphics at 0x8B62 are three signs with the name for an empty place, ten digits, a bar, a gun, and a flag.

## The maze

A cell is 4 x 5 characters. The maze has 32 x 32 cells, and a wall in column 32 and row 32. The number of a cell: 0 free, 1 to 3 stone, 4 the top of a rope, 5 a rope, 6 its end.

1. Every cell gets a random stone: the low two bits of the next byte of the ROM that has them not 0.
2. From cell 15, 15, a walk of steps of two cells cuts passages: it looks at the four ways, goes a random one of those with two stones ahead, and remembers a cell with more than one. With no way left it goes back to the last one that it remembers. All cells with two odd numbers are free then.
3. Columns 1, 3 and so on to 31, from the top: where the cell below a cell with odd numbers is free, a rope goes from it through the next one to the third.
4. Fred starts in row 31, in a random free cell. The way out is above a random free cell of row 1, which becomes the end of a rope.
5. Rows 40 to 42, columns 0 to 3, get stones around two free cells: the cage.

What is outside the maze is sand. Above it is sky.

The address of a cell is 0xE000 + 32 x row OR column, with no check. So a column of 32 or more is another cell of the same rows, and a row above 32 is what is behind the maze.

## Random numbers

The next byte of the ROM, at an address that goes up by 1 each time. A level starts at the address with the low byte R, of 7 bits, and the high byte (R - 4) AND 31. So there are 128 places to start from. The new game has the same ROM from the card, `C:/machines/next/48.rom`, and the same 128. After each pass the address loses bits 14 and 15. In a pass it can go past 0x3FFF, into the screen. Two numbers for a place are the next byte, and the one after it, which is also the first of the next try. The row is never 31.

## Levels

0xAC35 has 6 lines of 24 bytes: 8 counts, and 8 distances that follow from them.

| Level | Drops | Rats | Ghosts | Lizards | Mummies | Bats | Skeletons | Items |
|---|---|---|---|---|---|---|---|---|
| 1 | 20 | 40 | 10 | 0 | 0 | 0 | 0 | 16 |
| 2 | 25 | 25 | 10 | 10 | 5 | 0 | 0 | 17 |
| 3 | 30 | 30 | 10 | 15 | 10 | 5 | 0 | 18 |
| 4 | 30 | 30 | 15 | 20 | 15 | 10 | 5 | 19 |
| 5 | 35 | 35 | 15 | 30 | 15 | 15 | 10 | 21 |
| 6 | 1 | 1 | 1 | 0 | 0 | 30 | 20 | 25 |

After level 6 comes line 1 again. The game then asks whether the player wants to go on or to set the numbers. With the second answer it asks for the eight numbers before each level, and writes them over line 1, where they stay for the next games. Limits: drops and rats 1 to 60, ghosts 1 to 30, lizards to 60, mummies to 30, bats to 40, skeletons to 30, and the number for bullets plus 16, to 40, is that of the items.

## A pass

The game has no clock. A pass is: Fred, the shot, everything is drawn from the bullet up, what touches what, the picture goes to the screen, the sound, everything is taken away again, everything moves.

Its time in T-states, with the screen's contention: 664633, and for each thing in the level: rat 944, drop 628, ghost 2127, mummy 2018, bat 1926, lizard 1395, skeleton 2877, item 656. For each one near Fred: drop 1494, ghost 5609, mummy 4464, bat 3026, lizard 433, skeleton 6636. When Fred comes to another cell, 95475. When he takes a map, 900000. That is 10 to 13 frames. The machine stops for a sound, and its time comes to this.

### Fred

His place is in characters. Sideways he moves in a cell of 4, and up and down in one of 5. A key works in this order: up, down, left, right. The original's keys are R, E, Q, W, and T to fire.

- **Left and right:** first he turns, which takes a pass. Then he goes one character in each pass. From the middle of a cell he needs a cell that is not stone. If the cell below that one is a rope, he jumps over it.
- **Up, on the floor:** he jumps, one character high, for three passes. If in the second he is in the middle of a cell with a rope, he holds it.
- **Up and down, on a rope:** one character in a pass. Down also works from the floor, above a rope.
- **Left and right, on a rope:** he jumps off, for three passes. A jump over a hole takes four. He goes one character in each.
- **Fire:** not on a rope, with one bullet in the air at most. He has six for each level.

The bullet starts 3 characters left or 4 right of him, one or two rows down, and flies 3 characters in a pass. It ends at a stone, outside the view, or in something. Only then does the number of bullets go down.

### What moves

The state of a thing has its cell, its place in characters, and a byte: the way (0 left, 1 right, 2 up, 3 down), the part of the cell across and down, and a step.

- **Rats** walk on floors, and turn at a wall and at a hole.
- **Drops** hang at the ceiling, grow for five passes, fall four characters, and come again.
- **Ghosts** fly in a line. At a stone they go on into it with a chance of 2 in 8, else they take another way. At the edge of the maze they turn.
- **Mummies** walk in every second pass, fall into holes, and turn at a wall. At the second wall since a fall they are gone, and come back in another place, in the upper half.
- **Bats** turn left or right in each cell. With a chance of 1 in 16 in each pass they stop for some time, and with another they fly twice as fast for some time.
- **Lizards** live on the two walls of a shaft with a rope, and cross it with a chance of 1 in 64 in each pass.
- **Skeletons** walk and climb. One that walks turns when Fred is in another row, one that climbs when he is in another column.

### What touches what

The view is made of characters, and the last thing that is drawn owns its characters. The order is: bullet, rats, drops, ghosts, mummies, bats, lizards, skeletons, puffs, Fred, items. Only things near Fred are drawn, so only those count.

- Fred is hurt when a character of his with any ink is over one of an enemy. He loses 1 of 15 and is safe for the next five passes. When 1 is left, the next hit is the end.
- A bullet hits what is over one of its three upper characters. It scores 200. A ghost turns round. A mummy is gone, and comes back. Bats and skeletons go to the cage. The last three leave a puff.
- Fred takes an item when any of his 16 characters is over it. A bullet takes one too.

| Item | What it gives |
|---|---|
| 0 map | the passages 10 cells around Fred, in the panel |
| 1 | 2 of life |
| 2 | 800, from level 2 |
| 3 | 1000, from level 3 |
| 4 | six bullets |
| 5, 7 | 500 |
| 6 | 1500, from level 4 |

A level with n items has one of each of the types 0 to 7, except that one from a later level is another random type. Items 9 to 15 are random, and from the 16th on they are bullets.

### The way out

Fred leaves when he holds the rope at the way out. He gets 5000, 1000 for each treasure (items 2, 3, 5, 6 and 7), and 2 of life.

## Faults that a player can see

- From ten treasures on, the bonus is wrong: the number is changed to BCD, and then counted in binary. Ten give 16000.
- When a ghost at the edge of the maze chooses the way that it had, all ghosts after it in the table stay where they are for that pass.
- A ghost that flies out of the view in the pass in which it is hit is hit again in each pass, until it is seen again.
- A bullet that ends at a stone in the pass in which it hits something counts twice.
- At the right edge of the view, a bullet ends at a stone that is at the left edge one row down.
- With no choice of the keys in the menu after the tape has loaded, no key works.

The new game has all of these but the last one: it starts with the original's keys.

## The sound

Everything is the ROM's beeper: a number of cycles, and a period p. A half cycle takes 4p + 120 T-states. A tone starts with the speaker on. After the last time that it goes off, the next tone starts in 428. Only the first of these that is true in a pass is heard:

| When | Tones: period, cycles |
|---|---|
| an item is taken, in the next pass | 100 tones: 219 down to 120, 5 |
| Fred is hurt | five times: 1000, 5 and 2000, 5 |
| a shot | 10 tones, 2 cycles, with periods from the first bytes of the ROM |
| up or down | twice: 300, 3 and 400, 3. Every second time 500 and 600 |
| a jump | 999, 998, 997, then 10 tones each 40 lower, 5 |
| left or right, every second character, and the end of a jump | 999, 2 and 998, 2 |

The end of a game has six tones of 201 cycles, 500 and then each 100 higher, while Fred goes through the inks 5 to 0. The picture is drawn before each one, which takes 586000 T-states. The way out has the 19 notes at 0xAFFF, twice: half the cycles, then the period. The screen of the best scores has the notes at 0x828C: how many times, the period, the cycles. Those with 0 cycles are pauses, of 43000 T-states.

## Menus

The menu has the name FRED in rows 1 to 3, in blocks, the options in rows 5, 7, 9 and 11, and the makers from row 13 on. The new game shows the name of the loading screen in place of the blocks, so its rows are lower.

After about 9 seconds with no key, the menu shows the best scores with their tune, until it is over or SPACE is down. The same screen comes after each game. A new score goes in the table above the first that is lower. The player chooses three letters with 1 and 2, and ENTER takes each.
