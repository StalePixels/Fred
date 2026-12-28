/* What the parts of the program share: the pages, main memory, and the calls into
 * the banks. The rules are in rules/rules.h. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <arch/zxn.h>

#include "mem/mem.h"
#include "spooge.h"
#include "rules/rules.h"

/* --- pages above 9 ----------------------------------------------------------
 *
 * 10           0x4000: 216 tiles of the maze; 0x5B00: NextZXOS
 * 11           0x6000: the map of the maze's tilemap
 * 18 to 23     Layer 2
 * 28, 29       SPO/OGE: where the files are on the card
 * 32, 33       bank rules (16)
 * 34, 35       bank view (17)
 * 40 to 42     SPO/OGE: pages boot and disk, and the index of the pictures
 * 43           0x2000 in play: the maze, the things, the sprites, the sound (bank.h)
 * 44, 45       the ROM of a 48K Spectrum: random numbers, and the font
 * 48 to 51     the original from 0x4000, group game
 * 52 to 63     the finished pictures of group game
 * 64 to 69     the night behind the menus
 * 70 to 75     the frame of the game
 * 76 to 78     the sprites, cut in tiles of 16 x 16, 4 bits for a pixel
 * 79           the palettes
 * 80, 81       the name of the game, from the loading screen
 */
#define BANK_RULES    16
#define BANK_VIEW     17
#define PAGE_LOW      43
#define PAGE_ROM      44
#define PAGE_ORIG     DATA_GAME
#define PAGE_NIGHT    64
#define PAGE_FRAME    70
#define PAGE_SPRITES  76
#define PAGE_PALETTES 79
#define PAGE_LOGO     80

/* MMU2 and MMU3 are windows. A function that uses one maps it first, and nothing
 * expects to find it as it was. */
#define WIN_A         0x4000        /* MMU2 */
#define WIN_B         0x6000        /* MMU3 */

/* --- main memory: sys.c ----------------------------------------------------*/

void sys_start(void);
extern volatile uint8_t ticks;      /* frame interrupts */
extern uint8_t hz60;
void tick_wait(void);               /* for the next frame interrupt */
void frames_wait(uint16_t n);       /* n frames of 1/50 second, at 60 Hz too */

/* What the next interrupt sends: the sprites, 5 bytes each, and the scroll of the
 * tilemap. Fill them, then set picture_ready. */
#define SPRITES_MAX   100
extern LOW_RAM(LOW_SPRITES) uint8_t sprite_bytes[SPRITES_MAX * 5];
extern uint8_t sprite_n;
extern uint16_t scroll_x;
extern uint8_t scroll_y;
extern volatile uint8_t picture_ready;

/* The address of a DAT_* in the original.
 * WORKAROUND(z88dk const-sum-overflow-warning): the plain form is without the cast,
 * and warns where the sum is above 0x7FFF. */
#define ORIG_AT(offset)  ((uint16_t)(0x4000 + (offset)))
uint8_t orig8(uint16_t a);          /* a byte of the original, at its address */
uint8_t rom8(uint16_t a);           /* a byte of the 48K ROM */

/* --- main memory: keys.c ---------------------------------------------------*/

extern uint8_t control;             /* 0 the keyboard, 1 a Kempston joystick */
extern uint8_t keys[5][2];          /* up, down, left, right, fire: row and bit */
void keys_first(void);              /* the keys of the original */
uint8_t keys_read(void);            /* KEY_* of rules.h */
uint8_t row_read(uint8_t high);     /* the keys that are down in rows of port 0xFE */

/* --- main memory: sound.c --------------------------------------------------*/

void sound_start(void);             /* the copper's list */
void sound_frame(void);             /* from the interrupt */
void sound_fill(void);              /* makes samples ahead: once for each frame */
void sound_stop(void);
uint8_t sound_busy(void);
void sound_play(uint8_t what);      /* NOISE_*: the lowest bit */
void sound_beep(uint16_t period, uint16_t cycles);  /* one tone, as the ROM's beeper */
void sound_rest(uint16_t t);        /* T-states of silence before the next tone */
uint8_t sound_making(void);         /* 0: the next tone can follow with no gap */
void sound_wait(void);              /* until it is over */
uint16_t sound_time(uint8_t what);  /* of a NOISE_*, in 1/256 of a frame */

/* --- bank view -------------------------------------------------------------*/

void *view_start(void);             /* once, after the pictures are in RAM */
void *view_level(void);             /* the screen of a new level */
void *view_pass(void);              /* the state is what the next pass goes to */
void *view_flip(void);              /* that pass begins to show */
void *view_make(void *part);        /* the picture `part` of 256 of the way to that state */
void *view_clear(void);             /* the maze and the sprites go */
void *view_tint(uint8_t ink);       /* Fred in one colour of the original, 0 to 7 */

void *panel_draw(void);             /* what changed in the panel */
void *panel_grave(void);            /* the end of a game */
void *panel_out(void *bonus);       /* the way out: texts and points */

void *menu_run(void);               /* returns when a game starts */
void *menu_best(void);              /* the best of today, with the tune */
void *menu_name(void);              /* the score goes in the table, with a name */
void *menu_after(void);             /* after level 6: go on, or a level of one's own */
void *menu_own(void);               /* the numbers of that level */
extern uint8_t own_wanted;          /* the player wants to */
extern uint8_t best_score[4][6], best_name[4][3];     /* of today */

#endif
