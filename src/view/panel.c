/* The panel at the right, and what the view shows between two levels. */
#include <stdint.h>
#include <arch/zxn.h>

#include "view/view.h"

/* The colours of common, for the original's black, blue, red, magenta, green,
 * cyan, yellow and white. */
static const uint8_t inks[8] = { RAMP_WHITE, RAMP_BLUE, RAMP_FIRE, RAMP_FIRE, RAMP_GOLD, RAMP_BLUE, RAMP_GOLD, RAMP_WHITE };

/* The line of each row of the original's screen that has a name: the map, the life, the
 * score and the best score. The others are not shown. */
static const uint8_t name_lines[24] = {
    255, 255, 255, 255, 255, 41, 255, 255, 255, 255, 255, 255, 98, 255, 255, 255, 255, 137, 255, 255, 161, 255, 255, 255
};

static uint8_t old_bullets, old_depth, old_life, old_level;
BANK_ARRAY(uint8_t, old_score, 6);
#define NOT_YET     255

static void digits_put(const uint8_t *p, uint8_t x, uint8_t y)
{
    uint8_t n;

    ground_put(x, y, 36, 8);
    for (n = 6; n; --n, x += 6)
        udg_put(3 + *p++, x, y);
}

static void number_put(uint8_t v, uint8_t y)
{
    ground_put(230, y, 16, 8);
    char_put('0' + v / 10, 230, y, inks[7]);
    char_put('0' + v % 10, 238, y, inks[7]);
}

void panel_new(void)
{
    text_inks = inks;
    text_shade = 0;
    text_at(5, 26, 6);
    text_put(DAT_TEXT_PANEL, LEN_TEXT_PANEL, name_lines);
    udg_put(14, 210, 8);
    udg_put(15, 210, 16);
    char_put('L', 210, 24, inks[6]);
    digits_put(best_score[0], 210, 171);
    old_bullets = old_depth = old_life = old_level = NOT_YET;
    old_score[0] = NOT_YET;
}

/* The map around Fred: 20 x 20 cells of 2 x 2 pixels. */
static void map_put(void)
{
    uint8_t x, y, cx, cy = fred.y / 5 - 10, c;

    for (y = 0; y != 40; y += 2, ++cy)
        for (x = 0, cx = (fred.x >> 2) - 10; x != 40; x += 2, ++cx) {
            c = cx < 32 && cy < 32 ? cell(cx, cy) : 1;
            dots_put(208 + x, 51 + y, 2, 2, IS_WALL(c) ? 120 : c ? 12 : 117);
        }
}

/* 15 lights, 5 to a row. */
static void life_put(void)
{
    uint8_t n, x = 208, y = 109;

    for (n = 0; n != 15; ++n) {
        dots_put(x, y, 7, 6, n < fred.life ? 9 : 10);
        if (n < fred.life) {
            dots_put(x, y, 7, 1, 25);
            dots_put(x, y + 5, 7, 1, 122);
        }
        x += 8;
        if (x == 248) {
            x = 208;
            y += 7;
        }
    }
}

void *panel_draw(void)
{
    uint8_t n;

    if (fred.bullets != old_bullets)
        number_put(old_bullets = fred.bullets, 8);
    if (level != old_level)
        number_put((old_level = level) % 100, 16);
    n = fred.y / 5;
    if (n != old_depth)
        number_put(old_depth = n, 24);
    if (fred.life != old_life) {
        old_life = fred.life;
        life_put();
    }
    for (n = 0; n != 6; ++n)
        if (score[n] != old_score[n])
            break;
    if (n != 6) {
        for (n = 0; n != 6; ++n)
            old_score[n] = score[n];
        digits_put(score, 210, 147);
    }
    if (map_asked) {
        map_asked = 0;
        map_put();
    }
    return 0;
}

/* The scenes in the window of the view are drawn on Layer 2 while the maze still covers
 * it. view_clear then shows them, complete. */
void *panel_grave(void)
{
    view_wall();
    view_fill(8, 104);
    strip_put(PIC_MAZE_SAND, 4, 8, 104);
    view_fill(104, 184);
    text_ground = 0;
    text_shade = 1;
    strip_put(PIC_SCENE_GRAVE, 3, 88, 81);
    text_put(DAT_TEXT_OVER, LEN_TEXT_OVER, 0);
    view_clear();
    text_ground = PAGE_FRAME;
    text_shade = 0;
    return 0;
}

/* The way out: Fred is under the sky, on the sand. `bonus` is the number of treasures as
 * the original shows it. */
void *panel_out(void *bonus)
{
    uint8_t n = (uint8_t)(uint16_t)bonus, k;

    strip_put(PIC_MAZE_SAND, 4, 8, 144);
    view_fill(144, 184);
    strip_put(PIC_MAZE_SKY, 4, 8, 8);
    view_fill(8, 168);
    text_ground = 0;
    text_shade = 1;
    strip_put(PIC_SCENE_LEAVES, 4, 88, 136);
    text_put(DAT_TEXT_BONUS, LEN_TEXT_BONUS, 0);
    for (k = 0; k != 2; ++k) {
        text_put(k ? DAT_TEXT_AT_BONUS : DAT_TEXT_AT_TREASURES, 3, 0);
        text_char('0' + (n >> 4));
        text_char('0' + (n & 15));
    }
    text_put(DAT_TEXT_ZEROS, LEN_TEXT_ZEROS, 0);
    view_clear();
    text_ground = PAGE_FRAME;
    text_shade = 0;
    return 0;
}
