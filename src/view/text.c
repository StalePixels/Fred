/* Characters and small pictures on Layer 2. The font is the ROM's, and the texts are
 * the original's: they are read from the player's file. */
#include <stdint.h>
#include <arch/zxn.h>

#include "view/view.h"

#define FONT     0x3D00
#define SPO_L2(y)  (SPO_PAGE_L2 + ((y) >> 5))

uint8_t text_ground = PAGE_NIGHT;
uint8_t text_shade;
const uint8_t *text_inks;

static uint8_t *line_at(uint8_t x, uint8_t y)
{
    ZXN_WRITE_MMU2(SPO_L2(y));
    return SP_PTR(WIN_A + ((uint16_t)(y & 31) << 8 | x));
}

void dots_put(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour)
{
    uint8_t n;
    uint8_t *p;

    for (; h; --h, ++y)
        for (p = line_at(x, y), n = w; n; --n)
            *p++ = colour;
}

void ground_put(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    uint8_t n;
    uint8_t *p;
    const uint8_t *q;

    if (!text_ground)
        return;
    for (; h; --h, ++y) {
        p = line_at(x, y);
        ZXN_WRITE_MMU3(text_ground + (y >> 5));
        q = p + (WIN_B - WIN_A);
        for (n = w; n; --n)
            *p++ = *q++;
    }
}

/* The 8 bytes of a character: of the font, or a block of quarters. */
BANK_ARRAY(uint8_t, shape, 8);

static void shape_of(uint8_t c)
{
    uint8_t n, b;
    const uint8_t *q;

    if (c >= 128 && c < 144) {
        for (n = 0; n != 8; ++n) {
            b = n < 4 ? c : c >> 2;
            shape[n] = (b & 1 ? 0x0F : 0) | (b & 2 ? 0xF0 : 0);
        }
        return;
    }
    ZXN_WRITE_MMU3(PAGE_ROM + 1);
    q = SP_PTR(WIN_B + (FONT & 0x1FFF) + ((uint16_t)(uint8_t)(c - 32) << 3));
    for (n = 0; n != 8; ++n)
        shape[n] = *q++;
}

void char_put(uint8_t c, uint8_t x, uint8_t y, uint8_t ink)
{
    uint8_t n, bits, before = 0, k, ramp = ink >= RAMP_GOLD;
    uint8_t *p;

    shape_of(c);
    for (n = 0; n != 8; ++n, ++y) {
        p = line_at(x, y);
        bits = shape[n];
        for (k = 8; k; --k, ++p, bits <<= 1, before <<= 1) {
            if (bits & 0x80)
                *p = ink;
            else if (text_shade && before & 0x80)
                *p = text_shade;
        }
        before = shape[n] >> 1;
        ink += ramp;
    }
}

/* ---- the printing of the original ---- */

static uint8_t at_row, at_column, ink_now;
static const uint8_t *row_lines;

void text_at(uint8_t row, uint8_t column, uint8_t ink)
{
    at_row = row;
    at_column = column;
    ink_now = text_inks[ink];
}

void text_char(uint8_t c)
{
    uint8_t y = row_lines ? row_lines[at_row] : at_row << 3;

    if (y < 185) {
        ground_put(at_column << 3, y, 8, 8);
        if (c == 32)
            ;
        else if (c < 144)
            char_put(c, at_column << 3, y, ink_now);
        else
            udg_put(c - 144, at_column << 3, y);
    }
    if (++at_column == 32) {
        at_column = 0;
        ++at_row;
    }
}

void text_put(uint16_t at, uint16_t length, const uint8_t *row_y)
{
    uint16_t end;
    uint8_t c;

    row_lines = row_y;
    at += 0x4000;
    for (end = at + length; at != end; ++at) {
        c = orig8(at);
        if (c >= 32) {
            text_char(c);
            continue;
        }
        switch (c) {
        case 13:
            ++at_row;
            at_column = 0;
            break;
        case 16:
            c = orig8(++at);
            if (c < 8)
                ink_now = text_inks[c];
            break;
        case 22:
            at_row = orig8(++at);
            at_column = orig8(++at);
            break;
        case 23:                        /* TAB, and the high byte of its column */
            at_column = orig8(++at);
            ++at;
            break;
        case 17:
        case 18:
            ++at;
        }
    }
    row_lines = 0;
}

/* ---- pictures ---- */

static pic_t pic;

static void cell_put(const uint8_t *q, uint8_t x, uint8_t y)
{
    uint8_t n, k, c;
    uint8_t *p;

    for (n = 8; n; --n, ++y)
        for (p = line_at(x, y), k = 8; k; --k, ++p) {
            c = *q++;
            if (c != PIC_TRANSPARENT)
                *p = c;
        }
}

void udg_put(uint8_t n, uint8_t x, uint8_t y)
{
    pic_get(PIC_PANEL_UDG, &pic);
    ZXN_WRITE_MMU3(pic.page);
    cell_put(SP_PTR(WIN_B + pic.off + ((uint16_t)n << 6)), x, y);
}

void sign_put(uint8_t n, uint8_t x, uint8_t y, uint8_t ink)
{
    uint8_t i, k;
    uint8_t *p;
    const uint8_t *q;

    pic_get(PIC_PANEL_UDG, &pic);
    ZXN_WRITE_MMU3(pic.page);
    q = SP_PTR(WIN_B + pic.off + ((uint16_t)n << 6));
    for (i = 8; i; --i, ++y)
        for (p = line_at(x, y), k = 8; k; --k, ++p)
            if (*q++ != PIC_TRANSPARENT)
                *p = ink;
}

/* A picture of characters, one under the other: `columns` of them in a row. */
void strip_put(uint8_t n, uint8_t columns, uint8_t x, uint8_t y)
{
    uint8_t i, left;
    const uint8_t *q;

    pic_get(n, &pic);
    ZXN_WRITE_MMU3(pic.page);
    q = SP_PTR(WIN_B + pic.off);
    left = (uint8_t)(pic.h >> 3);
    for (; left; y += 8)
        for (i = 0; i != columns; ++i, --left, q += 64)
            cell_put(q, x + (i << 3), y);
}

void logo_put(uint8_t x, uint8_t y)
{
    uint8_t h, k, c;
    uint8_t *p;
    const uint8_t *q;

    for (h = 0; h != LOGO_HIGH; ++h, ++y) {
        ZXN_WRITE_MMU3(PAGE_LOGO + (h >> 6));
        q = SP_PTR(WIN_B + ((uint16_t)(h & 63) << 7));
        for (p = line_at(x, y), k = 128; k; --k, ++p) {
            c = *q++;
            if (c != PIC_TRANSPARENT)
                *p = c;
        }
    }
}

void picture_put(uint8_t n, uint8_t x, uint8_t y)
{
    uint8_t h, k, c, page;
    uint8_t *p;
    const uint8_t *q;
    uint16_t off;

    pic_get(n, &pic);
    page = pic.page;
    off = pic.off;
    for (h = (uint8_t)pic.h; h; --h, ++y) {
        ZXN_WRITE_MMU3(page);
        q = SP_PTR(WIN_B + off);
        p = line_at(x, y);
        k = 0;
        do {
            c = *q++;
            if (c != PIC_TRANSPARENT)
                *p = c;
            ++p;
        } while (++k);
        off += 256;
        if (off >= 0x2000) {
            off -= 0x2000;
            ++page;
        }
    }
}
