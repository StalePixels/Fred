/* The rules: the maze, Fred, what moves in the maze, and the score.
 *
 * They change this state and know nothing of a picture, so they compile on
 * another computer too. docs/map.md describes them.
 *
 * A place is in characters of 8 x 8 pixels. A cell of the maze is 4 characters
 * wide and 5 high, and there are 32 x 32 of them, with a wall after the last. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>
#include "bank.h"

/* --- the maze --------------------------------------------------------------*/

#define MAZE_SIZE    0x560          /* rows 40 to 42 are the cage */
#define ROPE_TOP     4              /* 0 is free, 1 to 3 is stone */
#define ROPE         5
#define ROPE_END     6

extern LOW_RAM(LOW_MAZE) uint8_t maze[MAZE_SIZE];     /* 32 cells to a row */
extern uint8_t exit_x;              /* the way out is above this cell of row 1 */

/* --- Fred ------------------------------------------------------------------*/

typedef struct {
    uint8_t x, y;                   /* the place of his cell, and the part of it */
    uint8_t pic;                    /* PIC_LEFT and so on */
    uint8_t raised;                 /* one character up: he jumps, or is on a rope */
    uint8_t jump;                   /* passes that are left of a jump */
    uint8_t drift;                  /* a jump to the side: 1 left, 2 right */
    uint8_t rope;                   /* he holds one */
    uint8_t moved;
    uint8_t hurt;                   /* passes in which nothing can hurt him */
    uint8_t life;                   /* 1 to 15 */
    uint8_t bullets;
} fred_t;

#define PIC_LEFT      10            /* 10 to 12 */
#define PIC_RIGHT     13            /* 13 to 15 */
#define PIC_ROPE_R    16            /* 16, 17 */
#define PIC_ROPE_L    18            /* 18, 19 */

#define KEY_UP        1
#define KEY_DOWN      2
#define KEY_LEFT      4
#define KEY_RIGHT     8
#define KEY_FIRE      16

extern fred_t fred;
extern uint16_t fred_solid[10];     /* for each picture, bit n: character n has ink */

/* --- what moves ------------------------------------------------------------*/

enum { RAT, DROP, GHOST, MUMMY, BAT, LIZARD, SKELETON, KINDS };

typedef struct {
    uint8_t cx, cy;                 /* the cell. Some kinds keep a state in bits 5 to 7 of cx */
    uint8_t x, y;
    uint8_t st;                     /* bits 0 and 1 the way, 2 and 3 the part of the
                                     * cell across, 4 to 6 down, 7 the step. Rats
                                     * and drops have their own */
    uint8_t pic;                    /* skeletons */
    uint8_t shot;                   /* the bullet was under it when it was last seen */
} thing_t;

#define THINGS_MAX    310           /* 60 60 30 30 40 60 30 */
#define MUMMY_GONE    0xC0          /* cx & 0xE0 */

extern LOW_RAM(LOW_THINGS) thing_t things[THINGS_MAX];
extern thing_t *const first_of[KINDS];
extern uint8_t count_of[KINDS];
extern uint8_t seen_of[KINDS];      /* how many were near enough to draw */

typedef struct { uint8_t x, y, kind; } item_t;

#define ITEMS_MAX     40
#define ITEM_MAP      0
#define ITEM_LIFE     1
#define ITEM_BULLETS  4
#define ITEM_TAKEN    0x80

extern item_t items[ITEMS_MAX];
extern uint8_t items_n;

typedef struct { uint8_t x, y, step; } puff_t;     /* step has bit 7 while it shows */

#define PUFFS_MAX     11
extern puff_t puffs[PUFFS_MAX];

typedef struct { uint8_t x, y, left, on; } bullet_t;
extern bullet_t bullet;

/* The flash of the gun: 1 in the pass of the shot. */
extern uint8_t flash;

/* --- the game --------------------------------------------------------------*/

extern uint8_t level;               /* from 1 */
extern uint8_t level_row;           /* 1 to 6, its line of level_things */
extern uint8_t level_things[6][8];  /* drops rats ghosts lizards mummies bats skeletons items */
extern uint8_t cage[12];            /* 3 rows of 4 cells, from the original */
extern uint8_t treasures;           /* taken in this level */
extern uint8_t score[6];            /* a digit in each */
extern uint8_t map_asked;           /* a map was taken: the panel draws one */

/* What to hear in a pass. The lowest bit that is set wins, the others are lost. */
#define NOISE_ITEM    1
#define NOISE_HURT    2
#define NOISE_SHOT    4
#define NOISE_STEP    8
#define NOISE_JUMP    16
#define NOISE_WALK    32
extern uint8_t noise;

extern uint16_t random_at;          /* the place in the ROM of the last random number */
uint8_t random_byte(uint16_t at);   /* of the ROM. Not in the rules: main.c or a test */

void game_new(void);
void level_new(void);               /* the caller sets random_at */

/* A pass has two halves. The picture belongs between them. */
#define PASS_ON       0
#define PASS_DEAD     1
#define PASS_OUT      2
uint8_t pass_play(uint8_t keys);
uint8_t pass_end(void);

/* How long the original takes for the last pass, without its sound, in 1/256 of
 * a frame of 1/50 second. */
uint16_t pass_time(void);

void climb_out(void);               /* one of four steps after PASS_OUT */
uint8_t level_bonus(void);          /* returns the treasures as the screen shows them, in BCD */
void score_add(uint8_t n, uint8_t digit);   /* n times 1 in a digit, 0 the leftmost */

uint8_t cell(uint8_t x, uint8_t y);
#define IS_WALL(c)    ((c) && (c) < ROPE_TOP)
#define IS_ROPE(c)    ((c) >= ROPE_TOP && (c) <= ROPE_END)

/* For a level of the player's own: puts the numbers in their limits. */
void own_level(void);

#endif
