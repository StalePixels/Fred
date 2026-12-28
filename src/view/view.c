/* The picture of the game. Layer 2 has the frame and the panel. The tilemap has the
 * maze, behind a window of 192 x 176 pixels, and the hardware scrolls it. Everything
 * that moves is on sprites.
 *
 * A pass of the rules takes about 12 frames. In that time everything goes from its
 * last place to the new one in steps of a pixel.
 */
#include <stdint.h>
#include <arch/zxn.h>
#include <compress/zx7.h>
#include <intrinsic.h>

#include "dma/dma.h"
#include "palette/palette.h"
#include "sprite/sprite.h"
#include "view/view.h"

extern const uint8_t night0_zx7[], night1_zx7[], night2_zx7[];
extern const uint8_t frame0_zx7[], frame1_zx7[], frame2_zx7[];
extern const uint8_t back_bin[];

/* ---- the tiles of the maze ----
 * A cell of the maze is 4 x 5 tiles. These are the pictures of a cell, in the order
 * of their tiles. */
enum { CELL_ROPE, CELL_ROPE_TOP, CELL_ROPE_END, CELL_STONE1, CELL_STONE2, CELL_STONE3, CELL_SKY, CELL_SAND, CELL_EXIT, CELL_BACK,
       CELL_KINDS };

static const uint8_t cell_pics[CELL_BACK] = {
    PIC_MAZE_ROPE, PIC_MAZE_ROPE_TOP, PIC_MAZE_ROPE_END, PIC_MAZE_STONE1, PIC_MAZE_STONE2, PIC_MAZE_STONE3, PIC_MAZE_SKY,
    PIC_MAZE_SAND, PIC_MAZE_EXIT
};
/* The 16 colours of each. */
static const uint8_t cell_inks_room[CELL_KINDS] = { 0x90, 0x90, 0x90, 0x80, 0x80, 0x80, 0xB0, 0xA0, 0xB0, 0x80 };
BANK_TABLE(uint8_t, cell_inks);
/* For a cell of the maze: free, three stones, three ropes. */
static const uint8_t cell_of[7] = { CELL_BACK, CELL_STONE1, CELL_STONE2, CELL_STONE3, CELL_ROPE_TOP, CELL_ROPE, CELL_ROPE_END };

static pic_t pic;

/* 8 x 8 or 16 x 16 pixels of a byte to 4 bits. */
static void pack(uint8_t *to, const uint8_t *from, uint8_t n)
{
    for (; n; --n, from += 2)
        *to++ = from[0] << 4 | from[1] & 15;
}

static void tiles_make(void)
{
    uint8_t n, k;
    const uint8_t *q;
    uint8_t *p = SP_PTR(WIN_A);

    for (n = 0; n != CELL_BACK; ++n) {
        pic_get(cell_pics[n], &pic);
        ZXN_WRITE_MMU3(pic.page);
        ZXN_WRITE_MMU2(10);
        q = SP_PTR(WIN_B + pic.off);
        for (k = 20; k; --k, q += 64, p += 32)
            pack(p, q, 32);
    }
    ZXN_WRITE_MMU2(10);
    sp_dma_copy(back_bin, p, 640);
}

/* The tile and the colours of the character x, y of the world, which can be outside
 * the maze: -13 to 145 across, -10 to 180 down. */
static uint8_t tile_ink;

static uint8_t tile_at(int16_t x, int16_t y)
{
    uint8_t kind, cx, cy, part;

    if (y < 0) {
        kind = CELL_SKY;
        y += 10;
    } else if (x < 0 || x >= 132 || y >= 165) {
        kind = CELL_SAND;
        x += 16;
    } else {
        cx = (uint8_t)x >> 2;
        cy = (uint8_t)y / 5;
        if (cx == 32)
            kind = CELL_STONE1;
        else if (!cy && cx == exit_x)
            kind = CELL_EXIT;
        else
            kind = cell_of[maze[(uint16_t)cy << 5 | cx]];
    }
    tile_ink = cell_inks[kind];
    part = (uint8_t)y % 5;
    return kind * 20 + (part << 2) + ((uint8_t)x & 3);
}

/* w x h characters of the world on the tilemap, which has 40 x 32 and is a ring. */
static void world_put(int16_t x, int16_t y, uint8_t w, uint8_t h)
{
    uint8_t n, column, row = (uint8_t)y & 31, first;
    int16_t at;
    uint8_t *p, *line;

    first = (uint8_t)(x + 40);
    while (first >= 40)
        first -= 40;
    for (; h; --h, ++y) {
        line = SP_PTR(WIN_B + row * 80);
        column = first;
        p = line + column * 2;
        for (n = w, at = x; n; --n, ++at) {
            ZXN_WRITE_MMU3(11);
            *p++ = tile_at(at, y);
            *p++ = tile_ink;
            if (++column == 40) {
                column = 0;
                p = line;
            }
        }
        row = (row + 1) & 31;
    }
}

/* ---- the sprites ----
 * Each picture is cut into tiles of 16 x 16 when the program starts, 128 bytes each.
 * They stay in RAM. The hardware has room for 128, and a tile that a picture needs
 * goes there and stays until another needs its place. */
#define FIRST_PIC    PIC_FRED_LEFT0
#define PICS         (PIC_ITEM_ANKH - PIC_FRED_LEFT0 + 1)
#define TILES        170
#define SLOTS        128
#define NOWHERE      255

BANK_ARRAY(uint8_t, pic_tile, PICS);        /* the first tile of a picture */
BANK_ARRAY(uint8_t, pic_size, PICS);        /* columns, and rows times 16 */
BANK_ARRAY(uint8_t, pic_inks, PICS);        /* its 16 colours */
BANK_ARRAY(uint8_t, tile_slot, TILES);
BANK_ARRAY(uint8_t, slot_tile, SLOTS);
BANK_ARRAY(uint8_t, slot_used, SLOTS);      /* the picture that used it last */
static uint8_t slot_next, picture_no;

/* The width in characters of each kind of picture, from this one on. */
static const uint8_t widths[][2] = {
    { PIC_FRED_LEFT0, 4 }, { PIC_RAT_R0, 2 }, { PIC_GHOST_G0, 3 }, { PIC_LIZARD_L0, 1 }, { PIC_SKELETON_LEFT0, 4 },
    { PIC_SHOT_LEFT_WALK, 3 }, { PIC_ITEM_MAP, 2 }, { 255, 0 }
};

BANK_ARRAY(uint8_t, square, 256);

static void sprites_cut(void)
{
    uint8_t n, w, h, x, y, r, c, inks, tile = 0, next = 0, k;
    const uint8_t *q;
    uint8_t *p;
    uint16_t i;

    w = 0;
    for (n = 0; n != PICS; ++n) {
        if (n + FIRST_PIC == widths[next][0])
            w = widths[next++][1];
        pic_get(n + FIRST_PIC, &pic);
        h = (uint8_t)(pic.h >> 3) / w;
        pic_tile[n] = tile;
        pic_size[n] = (w + 1) >> 1 | ((h + 1) >> 1) << 4;
        inks = 0;
        for (y = 0; y < h; y += 2)
            for (x = 0; x < w; x += 2) {
                for (i = 0; i != 256; ++i)
                    square[i] = PIC_TRANSPARENT;
                ZXN_WRITE_MMU3(pic.page);
                for (r = 0; r != 2; ++r)
                    for (c = 0; c != 2; ++c) {
                        if (x + c >= w || y + r >= h)
                            continue;
                        q = SP_PTR(WIN_B + pic.off) + ((uint16_t)(uint8_t)((y + r) * w + x + c) << 6);
                        p = square + ((uint16_t)r << 7) + (c << 3);
                        for (k = 0; k != 64; ++k) {
                            *p = *q++;
                            if (*p != PIC_TRANSPARENT)
                                inks = *p & 0xF0;
                            ++p;
                            if ((k & 7) == 7)
                                p += 8;
                        }
                    }
                ZXN_WRITE_MMU2(PAGE_SPRITES + (tile >> 6));
                pack(SP_PTR(WIN_A + ((uint16_t)(tile & 63) << 7)), square, 128);
                ++tile;
            }
        pic_inks[n] = inks;
    }
    for (n = 0; n != TILES; ++n)
        tile_slot[n] = NOWHERE;
    for (n = 0; n != SLOTS; ++n)
        slot_tile[n] = NOWHERE;
}

/* 128 bytes from `from` to pattern slot `slot`. */
static const uint8_t *send_from;
static uint8_t send_slot;

static void pattern_send(void) __naked __preserves_regs(d,e,iyl,iyh)
{
__asm
    ld bc,0x303B
    ld a,(_send_slot)
    srl a
    jr nc,pattern_even
    or a,0x80
pattern_even:
    ld hl,(_send_from)
    di
    out (c),a
    ld bc,0x805B
    otir
    ei
    ret
__endasm;
}
/* The same in C:
static void pattern_send(void)
{
    uint8_t n;
    const uint8_t *p = send_from;

    intrinsic_di();
    IO_SPRITE_SLOT = send_slot >> 1 | (send_slot & 1) << 7;
    for (n = 128; n; --n)
        IO_SPRITE_PATTERN = *p++;
    intrinsic_ei();
}
 */

static uint8_t slot_for(uint8_t tile)
{
    uint8_t s = tile_slot[tile], n;

    if (s == NOWHERE) {
        /* One that this picture and the one that shows do not use. */
        for (n = SLOTS; n; --n) {
            slot_next = (slot_next + 1) & (SLOTS - 1);
            if ((uint8_t)(picture_no - slot_used[slot_next]) >= 2)
                break;
        }
        s = slot_next;
        if (slot_tile[s] != NOWHERE)
            tile_slot[slot_tile[s]] = NOWHERE;
        slot_tile[s] = tile;
        tile_slot[tile] = s;
        ZXN_WRITE_MMU2(PAGE_SPRITES + (tile >> 6));
        send_from = SP_PTR(WIN_A + ((uint16_t)(tile & 63) << 7));
        send_slot = s;
        pattern_send();
    }
    slot_used[s] = picture_no;
    return s;
}

static uint8_t *sprite_to;

/* A picture, with its corner at x, y of the view. */
static void picture_add(uint8_t n, int16_t x, int16_t y, uint8_t inks)
{
    uint8_t size, w, h, i, s, tile;
    int16_t sx;

    n -= FIRST_PIC;
    size = pic_size[n];
    w = size & 15;
    tile = pic_tile[n];
    if (!inks)
        inks = pic_inks[n];
    for (h = size >> 4; h; --h, y += 16)
        for (i = w, sx = x; i; --i, sx += 16, ++tile) {
            if (sx <= -16 || sx >= 192 || y <= -16 || y >= 176 || sprite_n == SPRITES_MAX)
                continue;
            s = slot_for(tile);
            sprite_to[0] = (uint8_t)(sx + 40);
            sprite_to[1] = (uint8_t)(y + 40);
            sprite_to[2] = inks;
            sprite_to[3] = 0xC0 | s >> 1;
            sprite_to[4] = 0x80 | (s & 1) << 6;
            sprite_to += 5;
            ++sprite_n;
        }
}

/* ---- what a pass shows ---- */

typedef struct {
    int16_t x, y;                   /* where it was, in pixels of the world */
    int8_t dx, dy;                  /* how far it goes, in characters */
    uint8_t pic, inks;
} act_t;

/* Two passes: the one that shows, and the one that comes next, which is made while
 * the first still shows. view_flip changes them over. */
#define ACTS_MAX     40
typedef struct {
    act_t *acts;
    uint8_t n;
    int16_t x, y;                   /* where the view comes from, in characters */
    int8_t dx, dy;                  /* how far it goes */
} show_t;

BANK_ARRAY(act_t, acts_a, ACTS_MAX);
BANK_ARRAY(act_t, acts_b, ACTS_MAX);
static show_t show_a, show_b;
static show_t *now = &show_a, *next = &show_b;

BANK_ARRAY(uint8_t, last_x, THINGS_MAX);
BANK_ARRAY(uint8_t, last_y, THINGS_MAX);
static uint8_t fred_x, fred_y, fred_foot;   /* the last pass */
static uint8_t jumped;                      /* nothing goes from its last place */

#define HURT_INKS    0xC0

static void act_add(uint8_t pic_no, uint8_t x, uint8_t y, uint8_t old_x, uint8_t old_y, uint8_t inks)
{
    act_t *a = next->acts + next->n;
    int8_t dx = x - old_x, dy = y - old_y;

    if (next->n == ACTS_MAX)
        return;
    if (jumped || dx > 4 || dx < -4 || dy > 4 || dy < -4) {
        dx = dy = 0;
        old_x = x;
        old_y = y;
    }
    /* Nothing is left of -8 or above -8, and nothing else is above 250. */
    a->x = (old_x > 240 ? (int16_t)old_x - 256 : (int16_t)old_x) * 8;
    a->y = (old_y > 240 ? (int16_t)old_y - 256 : (int16_t)old_y) * 8;
    a->dx = dx;
    a->dy = dy;
    a->pic = pic_no;
    a->inks = inks;
    ++next->n;
}

static uint8_t close_by(uint8_t x, uint8_t y)
{
    return (uint8_t)(x - fred.x + 16) < 34 && (uint8_t)(y - fred.y + 14) < 32;
}

static uint8_t pic_of(uint8_t kind, const thing_t *p)
{
    uint8_t st = p->st;

    switch (kind) {
    case RAT:
        return PIC_RAT_R0 + (st & 3);
    case DROP:
        return PIC_DROP_D0 + (st & 7);
    case GHOST:
        return PIC_GHOST_G0 + ((st & 1) << 1 | st >> 7);
    case MUMMY:
        return PIC_MUMMY_LEFT0 + (p->cx >> 5);
    case BAT:
        return PIC_BAT_B0 + ((st & 1) << 1 | st >> 7);
    case LIZARD:
        return PIC_LIZARD_L0 + (st & 7);
    }
    return PIC_SKELETON_LEFT0 + p->pic;
}

/* Makes the next picture list from the state. The top one is first, because the lowest sprite is on top: the original draws the
 * kinds in their order, and each kind from its first thing to its last. */
void *view_pass(void)
{
    uint8_t n, kind, foot = fred.y + !fred.raised, inks = fred.hurt ? HURT_INKS : 0;
    thing_t *p;
    uint8_t *lx, *ly;
    const item_t *q;
    const puff_t *u;

    next->acts = next == &show_a ? acts_a : acts_b;
    next->n = 0;
    n = fred.pic - PIC_LEFT + PIC_FRED_LEFT0;
    if (flash) {
        if (fred.pic < PIC_RIGHT)
            act_add(fred.pic == PIC_LEFT ? PIC_SHOT_LEFT : PIC_SHOT_LEFT_WALK, fred.x - 1, foot + 1, fred_x - 1, fred_foot + 1, inks);
        else
            act_add(fred.pic == PIC_RIGHT ? PIC_SHOT_RIGHT : PIC_SHOT_RIGHT_WALK, fred.x + 2, foot + 1, fred_x + 2, fred_foot + 1, inks);
    }
    for (q = items + items_n, kind = items_n; kind; --kind)
        if (--q, !(q->kind & ITEM_TAKEN) && close_by(q->x, q->y))
            act_add(PIC_ITEM_MAP + q->kind, q->x, q->y, q->x, q->y, 0);
    act_add(n, fred.x, foot, fred_x, fred_foot, inks);
    for (u = puffs + PUFFS_MAX, kind = PUFFS_MAX; kind; --kind)
        if (--u, u->step & 0x80 && close_by(u->x, u->y) && (u->step & 3) != 3)
            act_add(PIC_PUFF_P0 + (u->step & 3), u->x, u->y, u->x, u->y, 0);
    for (kind = KINDS; kind--;) {
        n = count_of[kind];
        p = first_of[kind] + n;
        lx = last_x + (uint16_t)(p - things);
        ly = last_y + (uint16_t)(p - things);
        for (; n; --n) {
            --p;
            --lx;
            --ly;
            if (close_by(p->x, p->y))
                act_add(pic_of(kind, p), p->x, p->y, *lx, *ly, 0);
            *lx = p->x;
            *ly = p->y;
        }
    }
    if (bullet.on && close_by(bullet.x, bullet.y))
        act_add(PIC_SHOT_BULLET, bullet.x, bullet.y, flash ? bullet.x : bullet.x + (bullet.left ? 3 : -3), bullet.y, 0);

    next->x = (int16_t)fred_x - 10;
    next->y = (int16_t)fred_y - 8;
    next->dx = fred.x - fred_x;
    next->dy = fred.y - fred_y;
    /* What comes into the view. The tilemap is larger, so it does not show yet. */
    if (next->dx)
        world_put(next->dx < 0 ? (int16_t)fred.x - 10 : (int16_t)fred.x + 14, next->y, 1, 23);
    if (next->dy)
        world_put(next->x, next->dy < 0 ? (int16_t)fred.y - 8 : (int16_t)fred.y + 14, 25, 1);
    fred_x = fred.x;
    fred_y = fred.y;
    fred_foot = foot;
    jumped = 0;
    return 0;
}

void *view_flip(void)
{
    show_t *s = now;

    now = next;
    next = s;
    return 0;
}

void *view_make(void *part_)
{
    uint16_t part = (uint16_t)part_;
    uint8_t n;
    int16_t x, y;
    const act_t *a = now->acts;

    while (picture_ready)
        ;
    ++picture_no;
    sprite_n = 0;
    sprite_to = sprite_bytes;
    x = now->x * 8 + ((int16_t)(now->dx * (int16_t)part) >> 5);
    y = now->y * 8 + ((int16_t)(now->dy * (int16_t)part) >> 5);
    for (n = now->n; n; --n, ++a)
        picture_add(a->pic, a->x + ((int16_t)(a->dx * (int16_t)part) >> 5) - x, a->y + ((int16_t)(a->dy * (int16_t)part) >> 5) - y, a->inks);
    /* The rest are off: a sprite that is not visible has its five bytes too. */
    for (n = sprite_n; n < SPRITES_MAX; ++n) {
        sprite_to[3] = 0x40;
        sprite_to += 5;
    }
    sprite_n = SPRITES_MAX;
    x += 280;                       /* the view starts at pixel 40 of the tilemap's 320 */
    if (x >= 320)
        x -= 320;
    if (x >= 320)
        x -= 320;
    if (x >= 320)
        x -= 320;
    if (x >= 320)
        x -= 320;
    scroll_x = x;
    scroll_y = (uint8_t)y - 40;
    picture_ready = 1;
    return 0;
}

/* ---- colours ----
 * Every set stays in RAM: 0 to 127 are common, then the stones of the six levels,
 * then the set of the menus. */
#define SET_BYTES    512

static void palette_put(uint8_t select, uint8_t first, uint8_t n, uint16_t from)
{
    const uint8_t *q = SP_PTR(WIN_B + from);

    ZXN_WRITE_MMU3(PAGE_PALETTES);
    ZXN_NEXTREGA(REG_PALETTE_CONTROL, select);
    ZXN_NEXTREGA(REG_PALETTE_INDEX, first);
    do {
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, *q++);
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, *q++);
    } while (--n);
}

static void palettes_keep(void)
{
    uint8_t n;

    load_palette(SET_COMMON, RPC_SELECT_LAYER_2_PALETTE_1);
    ZXN_WRITE_MMU3(PAGE_PALETTES);
    sp_pal_9bit_save(RPC_SELECT_LAYER_2_PALETTE_1, 0, SP_PTR(WIN_B), 128);
    for (n = 0; n != 6; ++n) {
        ZXN_WRITE_MMU3(11);
        load_palette(SET_STONE1 + n, RPC_SELECT_LAYER_2_PALETTE_1);
        ZXN_WRITE_MMU3(PAGE_PALETTES);
        sp_pal_9bit_save(RPC_SELECT_LAYER_2_PALETTE_1, 128, SP_PTR(WIN_B + 256) + ((uint16_t)n << 7), 64);
    }
    ZXN_WRITE_MMU3(11);
    load_palette(SET_BEST, RPC_SELECT_LAYER_2_PALETTE_1);
    ZXN_WRITE_MMU3(PAGE_PALETTES);
    sp_pal_9bit_save(RPC_SELECT_LAYER_2_PALETTE_1, 0, SP_PTR(WIN_B + 1024), 0);
    ZXN_WRITE_MMU3(11);
    load_palette(SET_LETTERS, RPC_SELECT_LAYER_2_PALETTE_1);
    ZXN_WRITE_MMU3(PAGE_PALETTES);
    sp_pal_9bit_save(RPC_SELECT_LAYER_2_PALETTE_1, RAMP_GOLD, SP_PTR(WIN_B + 1536), 32);
}

/* Fred in one ink of the original: how light each of his 16 colours is. */
static const uint8_t lights_room[16] = { 1, 3, 5, 0, 2, 4, 6, 3, 4, 6, 2, 4, 2, 3, 7, 5 };
BANK_TABLE(uint8_t, lights);

void *view_tint(uint8_t ink)
{
    uint8_t n, v, low, c;

    ZXN_NEXTREGA(REG_PALETTE_CONTROL, PAL_SPRITES);
    ZXN_NEXTREGA(REG_PALETTE_INDEX, HURT_INKS);
    for (n = 0; n != 16; ++n) {
        v = lights[n];
        low = v >> 2;
        if (ink)
            v = v > 5 ? 7 : v + 2;
        else
            v = low;
        c = (ink & 2 ? v : low) << 5 | (ink & 4 ? v : low) << 2 | (ink & 1 ? v : low) >> 1;
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, c);
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, (ink & 1 ? v : low) & 1);
    }
    return 0;
}

/* ---- the screens ---- */

static void screen_unpack(uint8_t page, const uint8_t *a, const uint8_t *b, const uint8_t *c)
{
    uint8_t n;

    for (n = 0; n != 3; ++n, page += 2) {
        ZXN_WRITE_MMU2(page);
        ZXN_WRITE_MMU3(page + 1);
        dzx7_standard((void *)(n == 0 ? a : n == 1 ? b : c), SP_PTR(WIN_A));
    }
}

static void screen_copy(uint8_t page)
{
    uint8_t n;

    for (n = 0; n != 6; ++n) {
        ZXN_WRITE_MMU2(SPO_PAGE_L2 + n);
        ZXN_WRITE_MMU3(page + n);
        sp_dma_copy(SP_PTR(WIN_B), SP_PTR(WIN_A), 0x2000);
    }
}

void scene_dark(void)
{
    IO_LAYER_2_CONFIG = 0;                          /* Layer 2, the tilemap and the sprites off */
    ZXN_NEXTREG(0x6B, 0);
    sp_spr_layers_set(RSLS_LAYER_PRIORITY_SUL | 0x40);
}

void scene_show(void) { IO_LAYER_2_CONFIG = IL2C_SHOW_LAYER_2; }

void scene_menu(void)
{
    scene_dark();
    screen_copy(PAGE_NIGHT);
    text_ground = PAGE_NIGHT;
    palette_put(PAL_LAYER2, 0, 0, 1024);
}

void *view_clear(void)
{
    ZXN_NEXTREG(0x6B, 0);
    sp_spr_layers_set(RSLS_LAYER_PRIORITY_SUL | 0x40);
    return 0;
}

/* The back wall of the corridors at 8, 8 of Layer 2, in the colours of the level. */
void view_wall(void)
{
    uint8_t n, y, k;
    uint8_t *p;
    const uint8_t *q = back_bin;

    for (n = 0; n != 20; ++n)
        for (y = 0; y != 8; ++y) {
            k = 8 + (n >> 2 << 3) + y;
            ZXN_WRITE_MMU2(SPO_PAGE_L2 + (k >> 5));
            p = SP_PTR(WIN_A + ((uint16_t)(k & 31) << 8) + 8 + ((n & 3) << 3));
            for (k = 4; k; --k, ++q) {
                *p++ = 0x80 | *q >> 4;
                *p++ = 0x80 | *q & 15;
            }
        }
}

/* The 32 x 40 pixels at 8, y again and again, to the right and down to line `end`. */
void view_fill(uint8_t y, uint8_t end)
{
    uint8_t n;
    uint8_t *p;

    for (n = 0; y != end; ++y, ++n) {
        ZXN_WRITE_MMU2(SPO_PAGE_L2 + (y >> 5));
        p = SP_PTR(WIN_A + ((uint16_t)(y & 31) << 8) + 8);
        if (n < 40) {
            sp_dma_copy(p, p + 32, 160);        /* goes on from what it has just written */
            continue;
        }
        ZXN_WRITE_MMU3(SPO_PAGE_L2 + ((uint8_t)(y - 40) >> 5));
        sp_dma_copy(SP_PTR(WIN_B + ((uint16_t)((uint8_t)(y - 40) & 31) << 8) + 8), p, 192);
    }
}

void *view_level(void)
{
    uint8_t n;
    uint16_t i, stones = 256 + ((uint16_t)(level_row - 1) << 7);

    scene_dark();
    screen_copy(PAGE_FRAME);
    text_ground = PAGE_FRAME;
    for (n = PAL_LAYER2; n <= PAL_TILES; n += 0x10) {
        palette_put(n, 0, 128, 0);
        palette_put(n, 128, 64, stones);
    }
    palette_put(PAL_LAYER2, RAMP_GOLD, 32, 1536);
    view_tint(2);
    panel_new();
    fred_x = fred.x;
    fred_y = fred.y;
    fred_foot = fred.y + 1;
    for (i = 0; i != THINGS_MAX; ++i)
        last_x[i] = last_y[i] = 0;
    jumped = 1;
    world_put((int16_t)fred.x - 10, (int16_t)fred.y - 8, 25, 23);
    view_pass();
    view_flip();
    view_make((void *)0);
    while (picture_ready)
        intrinsic_halt();
    scene_show();
    ZXN_NEXTREG(0x6B, 0x80);
    sp_spr_layers_set(RSLS_SPRITES_VISIBLE | RSLS_LAYER_PRIORITY_SUL | 0x40);
    return 0;
}

/* The name FRED is a part of the loading screen, which Layer 2 still shows. Here it
 * gets the gold of the menus: indexes 25 to 36 are its rows of colour, 40 its shadow. */
static void logo_keep(void)
{
    uint8_t x, y, c;
    const uint8_t *q;
    uint8_t *p;

    for (y = 0; y != LOGO_HIGH; ++y) {
        ZXN_WRITE_MMU3(SPO_PAGE_L2 + ((y + LOGO_Y) >> 5));
        ZXN_WRITE_MMU2(PAGE_LOGO + (y >> 6));
        q = SP_PTR(WIN_B + ((uint16_t)((y + LOGO_Y) & 31) << 8 | LOGO_X));
        p = SP_PTR(WIN_A + ((uint16_t)(y & 63) << 7));
        for (x = 0; x != 128; ++x) {
            c = *q++;
            if (c >= 25 && c <= 36)
                c = 40 + (uint8_t)(c - 25) * 5 / 6;
            else
                c = c == 40 && (y < 56 || x > 8) ? 52 : PIC_TRANSPARENT;
            *p++ = c;
        }
    }
}

void *view_start(void)
{
    logo_keep();
    ZXN_WRITE_MMU2(10);
    ZXN_WRITE_MMU3(11);
    palettes_keep();
    ZXN_WRITE_MMU3(11);
    screen_unpack(PAGE_NIGHT, night0_zx7, night1_zx7, night2_zx7);
    screen_unpack(PAGE_FRAME, frame0_zx7, frame1_zx7, frame2_zx7);
    sprites_cut();
    tiles_make();
    /* The tilemap: 40 x 32, the map at 0x6000, the tiles at 0x4000, no ULA. */
    ZXN_NEXTREG(0x68, 0x80);
    ZXN_NEXTREG(0x6E, 0x20);
    ZXN_NEXTREG(0x6F, 0x00);
    ZXN_NEXTREG(0x4C, 3);             /* the low half of PIC_TRANSPARENT */
    ZXN_NEXTREG(0x1C, 0x08);
    ZXN_NEXTREG(0x1B, 20);
    ZXN_NEXTREG(0x1B, 115);
    ZXN_NEXTREG(0x1B, 40);
    ZXN_NEXTREG(0x1B, 215);
    return 0;
}
