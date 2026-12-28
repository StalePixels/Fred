/* Start-up, then the game: the order of its scenes, and the time. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <arch/zxn/esxdos.h>
#include <errno.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "game.h"

#define VIEW    SP_BANK16(BANK_VIEW)
#define RULES   SP_BANK16(BANK_RULES)
/* The rules have results of 8 or 16 bits. They come back in the same registers as a
 * pointer. */
#define FN      (sp_far16_fn_t)
#define FN_N    (sp_far16_u8_fn_t)

/* The time since the last pass, and how long that pass takes, in 1/256 of a frame of
 * the original, which has 50 a second. */
static uint16_t elapsed;
uint16_t pass_long;
static uint8_t third, last_tick;

static void time_start(void)
{
    elapsed = 0;
    last_tick = ticks;
}

/* The next picture: where everything is at this part of the pass. */
static void picture(void)
{
    uint16_t part = elapsed + (hz60 ? 213 : 256);

    part = part >= pass_long ? 256 : (uint16_t)(((uint32_t)part << 8) / pass_long);
    sp_far16_ptr(view_make, (void *)part, VIEW);
    tick_wait();
    /* A picture that took longer than a frame does not make the game slower. */
    for (; last_tick != ticks; ++last_tick) {
        if (!hz60) {
            elapsed += 256;
            continue;
        }
        elapsed += 213;
        if (++third == 3) {
            third = 0;
            ++elapsed;
        }
    }
}

/* Pictures, until this many are left in the pass. */
static void pictures(uint8_t left)
{
    uint16_t rest = (uint16_t)left << 8;

    while (elapsed + rest < pass_long)
        picture();
}

static uint8_t r_get(void) __naked __preserves_regs(b,c,d,e,h,iyl,iyh)
{
__asm
    ld a,r
    ld l,a
    ret
__endasm;
}
/* The same in C: there is none, C cannot read the R register. */

/* The original reads R twice, 4 apart, so it has 128 places to start from. */
static void seed(void)
{
    uint8_t r = r_get() & 0x7F;

    random_at = (uint16_t)((uint8_t)(r - 4) & 0x1F) << 8 | r;
}

uint8_t pass_no;                        /* counts the passes that began to show */

static void pass_begin(uint16_t length)
{
    sp_far16(view_flip, VIEW);
    ++pass_no;
    pass_long = length;
}

/* A level, to its end. Returns what ended it.
 *
 * The work of a pass is spread over the pictures of the pass before it: the rules in
 * one, what to show in another. So no picture is late. */
static uint8_t play(void)
{
    uint8_t r, n, heard;
    uint16_t length;

    seed();
    sp_far16(FN level_new, RULES);
    sp_far16(view_level, VIEW);
    sp_far16(panel_draw, VIEW);
    time_start();
    pass_long = 3 * 256;
    for (;;) {
        pictures(2);
        r = (uint8_t)(uint16_t)sp_far16_u8(FN_N pass_play, keys_read(), RULES);
        heard = noise;
        length = (uint16_t)sp_far16(FN pass_time, RULES) + sound_time(heard);
        pictures(1);
        if (r == PASS_DEAD) {
            pictures(0);
            return r;
        }
        sp_far16(view_pass, VIEW);
        pictures(0);
        elapsed -= pass_long;
        pass_begin(length);
        if (heard)
            sound_play(heard);
        picture();
        r = (uint8_t)(uint16_t)sp_far16(FN pass_end, RULES);
        if (map_asked)
            pass_long += 3297;
        picture();
        sp_far16(panel_draw, VIEW);
        if (r == PASS_OUT)
            break;
    }
    pictures(0);
    /* Up the rope, and out. */
    for (n = 0; n != 4; ++n) {
        sp_far16(FN climb_out, RULES);
        sp_far16(view_pass, VIEW);
        time_start();
        pass_begin(2200);
        pictures(0);
    }
    frames_wait(15);
    n = (uint8_t)(uint16_t)sp_far16(FN level_bonus, RULES);
    sp_far16_ptr(panel_out, (void *)(uint16_t)n, VIEW);
    sp_far16(panel_draw, VIEW);
    return r;
}

/* The tune of the way out, twice: cycles times 2, then the period. */
static void tune_out(void)
{
    uint8_t n, k;
    uint16_t at, cycles, period;

    for (k = 0; k != 2; ++k)
        for (n = 0, at = ORIG_AT(DAT_SOUND_OUT); n != 19; ++n, at += 4) {
            cycles = (orig8(at) | (uint16_t)orig8(at + 1) << 8) >> 1;
            period = orig8(at + 2) | (uint16_t)orig8(at + 3) << 8;
            sound_beep(period, cycles + 1);
            while (sound_making())
                tick_wait();
        }
    sound_wait();
}

#define DEAD_REST   8

/* Fred goes through the colours of the original, then dark. */
static void dead(void)
{
    uint8_t n;
    uint16_t period = 500;

    sound_wait();
    fred.hurt = 1;
    for (n = 6; n; --n, period += 100) {
        sp_far16_u8(view_tint, n - 1, VIEW);
        sp_far16(view_pass, VIEW);
        sp_far16(view_flip, VIEW);
        sp_far16_ptr(view_make, (void *)256, VIEW);
        frames_wait(DEAD_REST);         /* the original draws the picture */
        sound_beep(period, 201);
        sound_wait();
    }
    sp_far16(panel_grave, VIEW);
    frames_wait(375);
}

/* The random numbers, the font and the sound of a shot are the ROM of a 48K Spectrum.
 * NextZXOS has that file on its card, drive C. Without it they are ROM 3, the BASIC
 * that is in the Next: it is another version, so the mazes are other ones. */
static void rom_load(void)
{
    uint8_t h, page;
    uint16_t n = 0;

    errno = 0;
    h = esx_f_open("C:/machines/next/48.rom", ESX_MODE_R | ESX_MODE_OPEN_EXIST);
    if (!errno) {
        for (page = 0; page != 2; ++page) {
            ZXN_WRITE_MMU3(PAGE_ROM + page);
            n += esx_f_read(h, SP_PTR(WIN_B), 0x2000);
        }
        esx_f_close(h);
    }
    if (n == 0x4000)
        return;
    ZXN_NEXTREG(REG_SPECTRUM_128K_MAPPING, 0x03);
    for (page = 0; page != 2; ++page) {
        ZXN_WRITE_MMU3(PAGE_ROM + page);
        memcpy(SP_PTR(WIN_B), (const void *)((uint16_t)page << 13), 0x2000);
    }
}

int main(void)
{
    uint8_t n, k;

    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load_group(GROUP_GAME);
    rom_load();
    ZXN_WRITE_MMU3(11);
    sp_far16(view_start, VIEW);
    /* No file is read from here on, so the ROM is not needed. */
    ZXN_WRITE_MMU1(PAGE_LOW);
    memset(SP_PTR(0x2000), 0, 0x2000);
    sys_start();
    keys_first();
    for (n = 0; n != 6; ++n)
        for (k = 0; k != 8; ++k)
            level_things[n][k] = orig8(ORIG_AT(DAT_LEVEL_TABLE) + n * 24 + k);
    for (n = 0; n != 12; ++n)
        cage[n] = orig8(0x8E49 + n);
    /* Which characters of Fred have ink: only those can touch an enemy. */
    for (n = 0; n != 160; ++n)
        for (k = 0; k != 8; ++k)
            if (orig8(0x9900 + ((uint16_t)n << 3) + k))
                fred_solid[n >> 4] |= 1 << (n & 15);
    for (;;) {
        sp_far16(menu_run, VIEW);
        sp_far16(FN game_new, RULES);
        while (play() == PASS_OUT) {
            tune_out();
            if (level == 6)
                sp_far16(menu_after, VIEW);
            if (level >= 6 && own_wanted) {
                sp_far16(menu_own, VIEW);
                sp_far16(FN own_level, RULES);
            }
        }
        dead();
        sp_far16(menu_name, VIEW);
        sp_far16(menu_best, VIEW);
    }
}
