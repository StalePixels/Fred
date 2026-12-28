/* The menus: the choice of the keys, the best of today, the name, and a level of the
 * player's own. Their texts are the original's. */
#include <stdint.h>
#include <arch/zxn.h>

#include "view/view.h"

/* The colours of the set `best`, for the original's eight inks. */
static const uint8_t inks[8] = { RAMP_WHITE, RAMP_BLUE, RAMP_FIRE, RAMP_FIRE, RAMP_GOLD, RAMP_BLUE, RAMP_GOLD, RAMP_WHITE };
#define SHADE    76


static void menu_start(void)
{
    scene_menu();
    text_inks = inks;
    text_shade = SHADE;
}

static uint8_t digit_down(void) { return row_read(0xF7); }      /* 1 to 5 */

static void beep(void)
{
    sound_beep(0x666, 0x33);
    sound_wait();
}

/* ---- the best of today ---- */

static void best_put(void)
{
    uint8_t n, k, x;

    menu_start();
    picture_put(PIC_BEST_TITLE, 0, 20);
    picture_put(PIC_BEST_GRAVES, 0, 64);
    text_shade = 0;
    for (n = 0; n != 4; ++n) {
        x = 24 + (n << 6);
        for (k = 0; k != 3; ++k) {
            /* Three signs of the original's are the name before there is another. */
            if (best_name[n][k] >= 144)
                sign_put(best_name[n][k] - 144, x + (k << 3), 80, 58);
            else
                char_put(best_name[n][k], x + (k << 3), 80, 58);
        }
        /* The base of the grave has the score, as in the original. */
        dots_put((n << 6) + 8, 128, 56, 1, 57);
        dots_put((n << 6) + 8, 129, 55, 7, 55);
        dots_put((n << 6) + 63, 129, 1, 7, 53);
        dots_put((n << 6) + 8, 136, 56, 1, 53);
        for (k = 0; k != 6; ++k)
            sign_put(3 + best_score[n][k], 18 + (n << 6) + k * 6, 129, 58);
    }
    scene_show();
}

/* Between two notes the original counts to ten, in T-states. */
#define NOTE_REST   43000

/* Until the tune is over, or SPACE. */
void *menu_best(void)
{
    uint16_t at = ORIG_AT(DAT_BEST_TUNE), period, cycles;

    best_put();
    for (; orig8(at); at += 5) {
        period = orig8(at + 1) | (uint16_t)orig8(at + 2) << 8;
        cycles = orig8(at + 3) | (uint16_t)orig8(at + 4) << 8;
        if (cycles)
            sound_beep(period, cycles + 1);
        else
            sound_rest(NOTE_REST);
        do {
            if (row_read(0x7F) & 1) {
                sound_stop();
                return 0;
            }
            tick_wait();
        } while (sound_making());
    }
    sound_wait();
    return 0;
}

/* ---- the menu ---- */

static const uint8_t row_of_room[8] = { 0xFE, 0xFD, 0xFB, 0xF7, 0xEF, 0xDF, 0xBF, 0x7F };
BANK_TABLE(uint8_t, row_of);

static void keys_ask(void)
{
    uint8_t n, r, k, bit;

    control = 0;
    menu_start();
    text_at(0, 0, 7);
    text_put(DAT_TEXT_KEYS, LEN_TEXT_KEYS, 0);
    scene_show();
    for (n = 0; n != 5; ++n) {
        while (row_read(0))
            tick_wait();
        for (k = 0; !k;) {
            tick_wait();
            for (r = 0; r != 8 && !k; ++r) {
                k = row_of[r];
                k = row_read(k);
                if (k) {
                    for (bit = 1; !(k & bit);)
                        bit <<= 1;
                    keys[n][0] = row_of[r];
                    keys[n][1] = bit;
                }
            }
        }
        beep();
        text_put(DAT_TEXT_OK, LEN_TEXT_OK, 0);
    }
    while (row_read(0))
        tick_wait();
}

/* The line of each row of the original's menu. Its rows 1 to 3 are the name in blocks:
 * here that is the name of the loading screen, and the rest is lower. */
static const uint8_t menu_lines[24] = {
    255, 255, 255, 255, 255, 70, 255, 80, 255, 90, 255, 100, 255, 113, 121, 129, 137, 145, 153, 161, 169, 177, 255, 255
};

static void menu_put(void)
{
    menu_start();
    logo_put(64, 2);
    text_at(0, 0, 7);
    text_put(DAT_TEXT_MENU, LEN_TEXT_MENU, menu_lines);
    scene_show();
}

void *menu_run(void)
{
    uint8_t k;
    uint16_t idle = 0;

    if (!best_name[0][0])
        for (k = 0; k != 12; ++k)
            best_name[0][k] = orig8(ORIG_AT(DAT_BEST_NAMES) + k);
    menu_put();
    for (;;) {
        tick_wait();
        k = digit_down();
        if (k & 8)
            return 0;
        if (k & 4) {
            keys_ask();
            menu_put();
            idle = 0;
        } else if (k & 3) {
            keys_first();
            control = k & 2 ? 0 : 1;
            beep();
            idle = 0;
        } else if (++idle == 450) {
            menu_best();
            menu_put();
            idle = 0;
        }
    }
}

/* ---- the name ---- */

void *menu_name(void)
{
    uint8_t n, k, i, c;

    for (n = 0; n != 4; ++n) {
        for (k = 0; k != 6 && score[k] == best_score[n][k]; ++k)
            ;
        if (k != 6 && score[k] > best_score[n][k])
            break;
    }
    if (n == 4)
        return 0;
    for (i = 3; i > n; --i) {
        for (k = 0; k != 6; ++k)
            best_score[i][k] = best_score[i - 1][k];
        for (k = 0; k != 3; ++k)
            best_name[i][k] = best_name[i - 1][k];
    }
    for (k = 0; k != 6; ++k)
        best_score[n][k] = score[k];
    menu_start();
    text_at(0, 0, 7);
    text_put(DAT_TEXT_NAME, LEN_TEXT_NAME, 0);
    scene_show();
    for (k = 0; k != 3; ++k) {
        c = 'A';
        for (;;) {
            ground_put(112 + (k << 3), 104, 8, 8);
            char_put(c, 112 + (k << 3), 104, inks[6]);
            frames_wait(12);
            i = digit_down();
            if (i & 1)
                c = c == 'A' ? 'Z' : c - 1;
            else if (i & 2)
                c = c == 'Z' ? 'A' : c + 1;
            else if (row_read(0xBF) & 1)
                break;
        }
        best_name[n][k] = c;
    }
    return 0;
}

/* ---- after level 6 ---- */

void *menu_after(void)
{
    uint8_t k;

    menu_start();
    text_at(0, 0, 7);
    text_put(DAT_TEXT_CHOICE, LEN_TEXT_CHOICE, 0);
    scene_show();
    do {
        tick_wait();
        k = digit_down();
    } while (!(k & 3));
    own_wanted = !(k & 1);
    while (digit_down())
        tick_wait();
    return 0;
}

/* The digit that is down, or 255. */
static uint8_t number_key(void)
{
    uint8_t k = row_read(0xF7), n;

    for (n = 1; n != 6; ++n, k >>= 1)
        if (k & 1)
            return n;
    k = row_read(0xEF);
    for (n = 10; n != 5; --n, k >>= 1)
        if (k & 1)
            return n == 10 ? 0 : n;
    return 255;
}

void *menu_own(void)
{
    uint8_t n, k, v, d;

    menu_start();
    text_at(0, 0, 7);
    text_put(DAT_TEXT_OWN_TITLE, LEN_TEXT_OWN_TITLE, 0);
    scene_show();
    for (n = 0; n != 8; ++n) {
        text_put(DAT_TEXT_OWN + n * 26, 26, 0);
        v = 0;
        for (k = 0; k != 2; ++k) {
            text_at(5 + (n << 1), 20 + k, 6);
            text_char('_');
            do {
                tick_wait();
                d = number_key();
            } while (d == 255);
            text_at(5 + (n << 1), 20 + k, 7);
            text_char('0' + d);
            v = v * 10 + d;
            while (number_key() != 255)
                tick_wait();
        }
        level_things[0][n] = v;
    }
    return 0;
}
