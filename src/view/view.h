/* What the files of bank view share. */
#ifndef VIEW_H
#define VIEW_H

#include "game.h"

/* view.c */
#define PAL_LAYER2    0x10          /* NextReg 0x43: the palette to write */
#define PAL_SPRITES   0x20
#define PAL_TILES     0x30
void scene_menu(void);              /* the night, with no maze and no sprites */
void scene_dark(void);              /* nothing shows until scene_show */
void scene_show(void);
void view_wall(void);               /* one cell of the back wall at 8, 8 */
void view_fill(uint8_t y, uint8_t end);     /* the cell at 8, y fills the view to a line */

/* text.c: characters on Layer 2. An ink from RAMP_GOLD on is a ramp: a colour for each
 * of the 8 rows of a letter. */
#define RAMP_GOLD      192
#define RAMP_WHITE     200
#define RAMP_BLUE      208
#define RAMP_FIRE      216
extern uint8_t text_ground;         /* the page of the picture behind the text, or 0: the
                                     * text goes over what is there */
extern uint8_t text_shade;          /* index of the shadow, or 0 for none */
extern const uint8_t *text_inks;    /* an index for each of the original's 8 inks */
void ground_put(uint8_t x, uint8_t y, uint8_t w, uint8_t h);    /* that picture again */
void char_put(uint8_t c, uint8_t x, uint8_t y, uint8_t ink);
/* Prints a text of the original, with its places and inks. row_y gives the line of
 * each row, or 0 for 8 times the row. */
void text_put(uint16_t at, uint16_t length, const uint8_t *row_y);
void text_at(uint8_t row, uint8_t column, uint8_t ink);
void text_char(uint8_t c);
void udg_put(uint8_t n, uint8_t x, uint8_t y);      /* sign n of the panel, in its colours */
void sign_put(uint8_t n, uint8_t x, uint8_t y, uint8_t ink);  /* the same in one colour */
void dots_put(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour);
void picture_put(uint8_t n, uint8_t x, uint8_t y);  /* a picture 256 pixels wide */
void logo_put(uint8_t x, uint8_t y);
void strip_put(uint8_t n, uint8_t columns, uint8_t x, uint8_t y);  /* one of characters */

/* panel.c */
void panel_new(void);

/* The name of the game: where it is in the loading screen. It is 128 wide. */
#define LOGO_X    64
#define LOGO_Y    4
#define LOGO_HIGH 66

#endif
