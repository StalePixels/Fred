/* The sound. The original has only the speaker of the Spectrum, and the ROM's beeper:
 * a tone is a number of cycles, and half a cycle takes 4 T-states for each unit of
 * its period, and 120 more. It starts with the speaker on. The last half cycle, with
 * the speaker off, is only the time until the next tone. The machine stops for each
 * sound.
 *
 * Here the tones become samples, one for each video line, and the copper writes one
 * to the DAC at each line. wave is a ring: sound_fill writes at wave_in, the interrupt
 * reads at wave_out. The time of a pass has the length of its sound in it, so a sound
 * ends before the next one starts.
 */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "copper/copper.h"
#include "game.h"

#define LINE_T     224                  /* T-states of the original in a line */
#define LINES      312                  /* of the copper's list */
#define REST       0x40
#define TONE_GAP   428                  /* T-states from a tone to the next */
#define WAVE       1024

LOW_RAM(LOW_WAVE) uint8_t wave[WAVE];
static volatile uint16_t wave_in, wave_out;
static uint8_t line_left = LINE_T, line_on;
static uint16_t frame_lines;
static uint8_t quiet;

/* ---- the tones ---- */

static uint8_t playing;                 /* a NOISE_*, or ONE_TONE */
#define ONE_TONE   128
static uint8_t tone_at;                 /* its tones so far */
static uint16_t period, cycles;         /* of the next tone */
static uint16_t half, halves;           /* the tone that goes on: T-states, and how many */
static uint8_t high_foot;               /* the two sounds of a step take turns */

/* The next tone of a sound, in period and cycles. Returns 0 after the last. */
static uint8_t tone_next(void)
{
    uint8_t n = tone_at++;

    switch (playing) {
    case NOISE_ITEM:
        if (n == 100)
            return 0;
        period = 219 - n;
        cycles = 5;
        return 1;
    case NOISE_HURT:
        if (n == 10)
            return 0;
        period = n & 1 ? 2000 : 1000;
        cycles = 5;
        return 1;
    case NOISE_SHOT:                    /* the first bytes of the ROM */
        if (n == 10)
            return 0;
        period = (uint16_t)(rom8(n + 1) & 3) << 8 | rom8(n);
        cycles = 2;
        return 1;
    case NOISE_STEP:
        if (n == 4)
            return 0;
        period = high_foot ? (n & 1 ? 600 : 500) : (n & 1 ? 400 : 300);
        cycles = 3;
        if (n == 3)
            high_foot ^= 1;
        return 1;
    case NOISE_JUMP:
        if (n == 13)
            return 0;
        cycles = 5;
        if (n < 3)
            period = 999 - n;
        else
            period -= 40;
        return 1;
    case NOISE_WALK:
        if (n == 2)
            return 0;
        period = 999 - n;
        cycles = 2;
        return 1;
    case ONE_TONE:
        return !n;
    }
    return 0;
}

/* In 1/256 of a frame of the original. */
uint16_t sound_time(uint8_t what)
{
    switch (what & -what) {
    case NOISE_ITEM: return 2788;
    case NOISE_HURT: return 2034;
    case NOISE_SHOT: return 322;
    case NOISE_STEP: return high_foot ? 182 : 119;
    case NOISE_JUMP: return 1496;
    case NOISE_WALK: return 94;
    }
    return 0;
}

void sound_play(uint8_t what)
{
    playing = what & -what;
    tone_at = 0;
    halves = 0;
    sound_fill();
}

void sound_beep(uint16_t p, uint16_t c)
{
    period = p;
    cycles = c;
    playing = ONE_TONE;
    tone_at = 0;
    halves = 0;
    sound_fill();
}

/* ---- the samples ---- */

static void line_put(void)
{
    wave[wave_in] = REST + (line_on >> 1);
    wave_in = (wave_in + 1) & (WAVE - 1);
    line_left = LINE_T;
    line_on = 0;
}

static void hold(uint8_t on, uint16_t t)
{
    while (t >= line_left) {
        if (on)
            line_on += line_left;
        t -= line_left;
        line_put();
    }
    line_left -= (uint8_t)t;
    if (on)
        line_on += (uint8_t)t;
}

/* Keeps two frames ahead, with not much more than one of them in a call. */
void sound_fill(void)
{
    uint16_t start = wave_in;

    if (!playing)
        return;
    while (((wave_in - wave_out) & (WAVE - 1)) < 700 && ((wave_in - start) & (WAVE - 1)) < 350) {
        if (!halves) {
            if (!tone_next()) {
                playing = 0;
                if (line_left != LINE_T)
                    line_put();
                return;
            }
            half = period * 4 + 120;
            halves = cycles * 2 - 1;
        }
        hold((uint8_t)halves & 1, half);
        if (!--halves)
            hold(0, TONE_GAP);
    }
}

void sound_stop(void)
{
    intrinsic_di();
    wave_in = wave_out = 0;
    intrinsic_ei();
    playing = 0;
    halves = 0;
    line_left = LINE_T;
    line_on = 0;
}

/* Silence after the last tone, before the next one. */
void sound_rest(uint16_t t) { hold(0, t); }

/* A tone is still being made. When it is not, about a frame of it is still to be
 * heard, and the next tone can follow with no gap. */
uint8_t sound_making(void) { return playing; }

uint8_t sound_busy(void) { return playing || wave_in != wave_out; }

void sound_wait(void)
{
    while (sound_busy())
        tick_wait();
}

/* Writes n samples from `from` to the copper's list, from the low byte of the
 * address in its memory. A sample is the low byte of a MOVE, 4 bytes from the next
 * one. When send_still is not 0, all of them are the first. */
static const uint8_t *send_from;
static uint8_t send_n, send_at, send_still;
static const uint8_t rest = REST;

static void samples_send(void) __naked __preserves_regs(d,e,iyl,iyh)
{
__asm
    ld a,(_send_still)
    or a,a
    ld a,0x23                   ; inc hl
    jr z,samples_step
    xor a,a                     ; nop
samples_step:
    ld (samples_inc),a
    ld hl,(_send_from)
    ld a,(_send_n)
    ld b,a
    ld a,(_send_at)
    ld c,a
samples_loop:
    ld a,c
    nextreg 0x61,a
    add a,4
    ld c,a
    ld a,(hl)
samples_inc:
    inc hl
    nextreg 0x60,a
    djnz samples_loop
    ret
__endasm;
}
/* The same in C:
static void samples_send(void)
{
    const uint8_t *p = send_from;
    uint8_t n = send_n, at = send_at;

    do {
        ZXN_NEXTREGA(REG_COPPER_CONTROL_L, at);
        ZXN_NEXTREGA(REG_COPPER_DATA, *p);
        at += 4;
        if (!send_still)
            ++p;
    } while (--n);
}
 */

/* A frame of samples, from the line that the beam comes to next. */
void sound_frame(void)
{
    uint16_t have = (wave_in - wave_out) & (WAVE - 1), todo = frame_lines, line, n;

    if (!have) {
        if (quiet)
            return;
        quiet = 1;
    } else
        quiet = 0;
    line = ((uint16_t)(ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_H) & 1) << 8 | ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L)) + 3;
    if (line >= frame_lines)
        line -= frame_lines;
    while (todo) {
        n = 64 - (line & 63);           /* to the end of 256 bytes */
        if (n > frame_lines - line)
            n = frame_lines - line;
        if (n > todo)
            n = todo;
        if (have) {
            if (n > have)
                n = have;
            if (n > WAVE - wave_out)
                n = WAVE - wave_out;
            send_still = 0;
            send_from = wave + wave_out;
            wave_out = (wave_out + n) & (WAVE - 1);
            have -= n;
        } else {
            send_still = 1;
            send_from = &rest;
        }
        ZXN_NEXTREGA(REG_COPPER_CONTROL_H, 0xC0 | (uint8_t)(line >> 6));
        send_at = (uint8_t)(line << 2) + 3;
        send_n = (uint8_t)n;
        samples_send();
        todo -= n;
        line += n;
        if (line == frame_lines)
            line = 0;
    }
}

/* A line of the copper's list: wait, then write the DAC. */
static uint16_t line_code[2];

void sound_start(void)
{
    uint16_t n;

    frame_lines = hz60 ? 262 : LINES;
    ZXN_WRITE_REG(REG_PERIPHERAL_3, ZXN_READ_REG(REG_PERIPHERAL_3) | 0x08);     /* the DACs on */
    sp_copper_mode(SP_COPPER_STOP);
    line_code[1] = SP_COPPER_MOVE(0x2D, REST);
    for (n = 0; n != LINES; ++n) {
        line_code[0] = SP_COPPER_WAIT(n, 0);
        sp_copper_load(n * 2, line_code, 2);
    }
    line_code[0] = SP_COPPER_HALT;
    sp_copper_load(LINES * 2, line_code, 1);
    sp_copper_mode(SP_COPPER_FRAME);
}
