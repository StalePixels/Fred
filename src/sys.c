/* The interrupt, the time, and bytes of the original and of the ROM. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "irq/irq.h"
#include "sprite/sprite.h"
#include "game.h"

volatile uint8_t ticks;
uint8_t hz60;
LOW_RAM(LOW_SPRITES) uint8_t sprite_bytes[SPRITES_MAX * 5];
uint8_t sprite_n;
uint16_t scroll_x;
uint8_t scroll_y;
volatile uint8_t picture_ready;

uint8_t best_score[4][6], best_name[4][3];

uint8_t own_wanted;

static uint8_t vectors[64];

uint8_t orig8(uint16_t a)
{
    a -= 0x4000;
    ZXN_WRITE_MMU3(PAGE_ORIG + (uint8_t)(a >> 13));
    return *SP_PTR(WIN_B + (a & 0x1FFF));
}

uint8_t rom8(uint16_t a)
{
    ZXN_WRITE_MMU3(PAGE_ROM + ((uint8_t)(a >> 8) >> 5 & 1));
    return *SP_PTR(WIN_B + (a & 0x1FFF));
}

uint8_t random_byte(uint16_t at) { return rom8(at); }

/* Sends sprite_n sprites of 5 bytes. */
static void sprites_send(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    ld bc,0x303B
    xor a,a
    out (c),a
    ld a,(_sprite_n)
    or a,a
    ret z
    ld hl,_sprite_bytes
    ld bc,0x0057
    ld e,a
sprites_next:
    ld b,5
    otir
    dec e
    jr nz,sprites_next
    ret
__endasm;
}
/* The same in C:
static void sprites_send(void)
{
    uint16_t n = sprite_n * 5;
    const uint8_t *p = sprite_bytes;

    IO_SPRITE_SLOT = 0;
    for (; n; --n)
        IO_SPRITE_ATTRIBUTE = *p++;
}
 */

static void frame(void)
{
    if (picture_ready) {
        ZXN_NEXTREGA(0x2F, (uint8_t)(scroll_x >> 8));
        ZXN_NEXTREGA(0x30, (uint8_t)scroll_x);
        ZXN_NEXTREGA(0x31, scroll_y);
        sprites_send();
        picture_ready = 0;
    }
    sound_frame();
    ++ticks;
}

void tick_wait(void)
{
    uint8_t t = ticks;

    sound_fill();
    while (t == ticks)
        intrinsic_halt();
}

void frames_wait(uint16_t n)
{
    uint8_t sixth = 5;

    for (; n; --n) {
        tick_wait();
        if (hz60 && !--sixth) {
            sixth = 5;
            tick_wait();
        }
    }
}

void sys_start(void)
{
    uint8_t *table = vectors + (0x20 - ((uint8_t)(uint16_t)vectors & 0x1F));

    hz60 = sp_video_is_60hz();
    sound_start();
    sp_spr_transparency_set(PIC_TRANSPARENT);
    /* The view: 192 x 176 pixels from 8, 8. */
    sp_spr_clip_set(8, 199, 8, 183);
    sp_irq_im2_on(table, frame);
}
