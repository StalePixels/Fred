/* How the things move, each kind in its own way, once in a pass. */
#include "rules/rules.h"
#include "rules/inside.h"

#define LEFT    0
#define RIGHT   1
#define UP      2
#define DOWN    3

#define WAY(p)     ((p)->st & 3)
#define ACROSS(p)  ((p)->st & 0x0C)     /* 0, 4, 8, 12: the part of the cell */
#define DEEP(p)    ((p)->st & 0x70)     /* 0, 0x10 to 0x40 */
#define STEP       0x80

static void way_set(thing_t *p, uint8_t way) { p->st = p->st & 0xFC | way; }

/* One character on. */
static void go(thing_t *p, uint8_t way)
{
    uint8_t st = p->st;

    switch (way) {
    case LEFT:
        --p->x;
        if (!(st & 0x0C)) {
            --p->cx;
            st |= 0x0C;
        } else
            st -= 4;
        break;
    case RIGHT:
        ++p->x;
        if ((st & 0x0C) == 0x0C) {
            ++p->cx;
            st &= 0xF3;
        } else
            st += 4;
        break;
    case UP:
        --p->y;
        if (!(st & 0x70)) {
            --p->cy;
            st |= 0x40;
        } else
            st -= 0x10;
        break;
    default:
        ++p->y;
        if ((st & 0x70) == 0x40) {
            ++p->cy;
            st &= 0x8F;
        } else
            st += 0x10;
    }
    p->st = st;
}

static void go_on(thing_t *p) { go(p, WAY(p)); }

/* ---- rats ----
 * Their state: bit 0 the step, bit 1 the picture, bits 2 and 3 the part of the
 * cell, bit 4 the way, 1 for left. */

static void rats_move(void)
{
    uint8_t n, part;
    thing_t *p = first_of[RAT];

    for (n = count_of[RAT]; n; --n, ++p) {
        part = p->st & 0x0C;
        if (!(p->st & 0x10)) {
            ++p->x;
            if (part == 0x0C) {
                ++p->cx;
                p->st &= 0xF3;
            } else {
                p->st += 4;
                if (part == 8 && (blocked(p->cx + 1, p->cy) || !blocked(p->cx + 1, p->cy + 1))) {
                    p->st = 0x1B;
                    --p->x;
                    continue;
                }
            }
        } else {
            --p->x;
            if (!part) {
                if (blocked(p->cx - 1, p->cy) || !blocked(p->cx - 1, p->cy + 1)) {
                    p->st = 0;
                    ++p->x;
                    continue;
                }
                --p->cx;
                p->st |= 0x0C;
            } else
                p->st -= 4;
        }
        p->st ^= 1;
    }
}

/* ---- drops ----
 * Their state: bits 0 to 2 the picture, bits 3 to 5 how far one fell. */

static void drops_move(void)
{
    uint8_t n, pic, fell;
    thing_t *p = first_of[DROP];

    for (n = count_of[DROP]; n; --n, ++p) {
        ++p->st;
        pic = p->st & 7;
        fell = p->st & 0x38;
        if (pic < 5)
            continue;
        if (pic == 7) {                 /* it was on the floor: a new one */
            p->st = 0;
            p->y -= 4;
        } else if (pic == 5 && fell == 0x20)
            p->st = 0x26;
        else if (pic == 6 || fell) {
            p->st = fell + 8 | 4;
            ++p->y;
        }
    }
}

/* ---- ghosts ---- */

/* A fault of the original: when the first random way is the old one, it takes the
 * second as it is. Returns 1 then. */
static uint8_t ghost_other_way(thing_t *p, uint8_t way)
{
    uint8_t r = rnd() & 3, again = r == way;

    if (again)
        r = rnd() & 3;
    way_set(p, r);
    return again;
}

static void ghosts_move(void)
{
    uint8_t n, way, x, y, edge;
    thing_t *p = first_of[GHOST];

    for (n = count_of[GHOST]; n; --n, ++p) {
        way = WAY(p);
        go(p, way);
        x = p->cx;
        y = p->cy;
        edge = 0;
        switch (way) {
        case LEFT:
            if (ACROSS(p) != 0x0C)
                goto stepped;
            edge = !x;
            break;
        case RIGHT:
            if (ACROSS(p) != 8)
                goto stepped;
            edge = ++x == 32;
            break;
        case UP:
            if (DEEP(p))
                goto stepped;
            edge = !--y;
            break;
        default:
            if (DEEP(p) != 0x20)
                goto stepped;
            edge = ++y == 32;
        }
        if (edge || blocked(x, y)) {
            go(p, way ^ 1);
            /* A ghost goes on through a stone at times, but not out. */
            if (!edge && (rnd() & 7) < 2)
                go(p, way);
            else if (ghost_other_way(p, way) && edge)
                return;                 /* that fault also stops the ghosts after this one */
        }
stepped:
        p->st ^= STEP;
    }
}

/* ---- mummies ----
 * Bits 5 to 7 of cx are the picture. Bit 7 of the state: it turned at a wall
 * and has not fallen since. */

#define PIC(n)  ((uint8_t)((n) << 5))

static uint8_t mummy_beat;              /* they walk in every second pass */

static void mummy_pic(thing_t *p, uint8_t pic) { p->cx = p->cx & 0x1F | pic; }

/* Into the hole beside it. */
static void mummy_fall(thing_t *p, uint8_t pic)
{
    go(p, WAY(p));
    mummy_pic(p, pic);
    p->st = p->st & 0x7C | DOWN;
    go(p, DOWN);
    go(p, DOWN);
}

void mummy_place(thing_t *p);

static void mummy_move(thing_t *p)
{
    uint8_t x = p->cx & 0x1F, part = ACROSS(p), way = WAY(p);

    if ((p->cx & 0xE0) == MUMMY_GONE) {
        mummy_place(p);
        return;
    }
    switch (way) {
    case LEFT:
    case RIGHT:
        if (part == (way ? 4 : 0) && blocked(way ? x + 1 : x - 1, p->cy)) {
            if (p->st & STEP) {         /* walls on both sides */
                mummy_pic(p, MUMMY_GONE);
                return;
            }
            p->st = p->st & 0x7C | STEP | way ^ 1;
            mummy_pic(p, way ? PIC(1) : PIC(4));
            return;
        }
        if (part == (way ? 0x0C : 8) && !blocked(way ? x + 1 : x, p->cy + 1)) {
            mummy_fall(p, way ? PIC(5) : PIC(2));
            return;
        }
        if (mummy_beat) {
            go(p, way);
            p->cx ^= way ? 0xE0 : 0x20;
        }
        return;
    case DOWN:
        if (DEEP(p) == 0x10 && blocked(x, p->cy + 1)) {
            way_set(p, UP);
            return;
        }
        go(p, DOWN);
        go(p, DOWN);
        return;
    default:                            /* it landed, and stands up */
        if (DEEP(p) == 0x10) {
            go(p, UP);
            return;
        }
        go(p, DOWN);
        if ((p->cx & 0xE0) == PIC(5)) {
            mummy_pic(p, PIC(4));
            way_set(p, RIGHT);
        } else {
            mummy_pic(p, PIC(1));
            way_set(p, LEFT);
        }
    }
}

static void mummies_move(void)
{
    uint8_t n;
    thing_t *p = first_of[MUMMY];

    if (!count_of[MUMMY])
        return;
    for (n = count_of[MUMMY]; n; --n, ++p)
        mummy_move(p);
    mummy_beat ^= 1;
}

/* ---- bats and skeletons: to turn ---- */

static uint8_t wall_ahead(const thing_t *p)
{
    uint8_t x = p->cx & 0x1F, y = p->cy;

    switch (WAY(p)) {
    case LEFT:  --x; break;
    case RIGHT: ++x; break;
    case UP:    --y; break;
    default:    ++y;
    }
    return blocked(x, y);
}

static const uint8_t turn_right[4] = { UP, DOWN, RIGHT, LEFT };
static const uint8_t turn_left[4] = { DOWN, UP, LEFT, RIGHT };

/* A quarter turn, to one side if it can, else on to the other side until the
 * way is free. */
static void turn(thing_t *p, uint8_t side)
{
    way_set(p, (side ? turn_right : turn_left)[WAY(p)]);
    if (!wall_ahead(p))
        return;
    do
        way_set(p, (side ? turn_left : turn_right)[WAY(p)]);
    while (wall_ahead(p));
}

/* ---- bats ----
 * Bits 6 and 7 of cx: 0 it flies, 1 it stays where it is, 2 it flies twice as
 * fast. */

static uint8_t in_cell(const thing_t *p) { return !(p->st & 0x7C); }

static void bats_move(void)
{
    uint8_t n, r;
    thing_t *p = first_of[BAT];

    for (n = count_of[BAT]; n; --n, ++p) {
        if (in_cell(p))
            turn(p, rnd() & 1);
        r = rnd();
        switch (p->cx & 0xC0) {
        case 0:
            r &= 15;
            if (r == 6 || r == 3)
                p->cx = p->cx & 0x1F | (r == 6 ? 0x40 : 0x80);
            go_on(p);
            break;
        case 0x40:
            if (!(r & 3)) {
                p->cx &= 0x1F;
                if (!(random_byte(random_at + 1) & 1))
                    p->st ^= 1;
            }
            break;
        default:
            if (!(r & 7))
                p->cx &= 0x1F;
            go_on(p);
            if (in_cell(p))
                turn(p, rnd() & 1);
            go_on(p);
        }
        p->st ^= STEP;
    }
}

/* ---- lizards ----
 * They live on the walls of a shaft with a rope. Bit 1 of the state is the way
 * down, bit 7 the wall that they go to when they cross. */

static uint8_t lizard_stops(const thing_t *p, uint8_t y)
{
    uint8_t x = p->cx;

    return blocked(x, y) || !blocked(x - 1, y) || !blocked(x + 1, y);
}

static void lizards_move(void)
{
    uint8_t n, part;
    thing_t *p = first_of[LIZARD];

    for (n = count_of[LIZARD]; n; --n, ++p) {
        part = ACROSS(p);
        if (part == 4 || part == 8)
            go(p, p->st >> 7);
        else if ((rnd() & 0x3F) == 3) {
            p->st ^= 0x80;
            go(p, p->st >> 7);
        } else if (!(p->st & 2)) {
            if (!DEEP(p) && lizard_stops(p, p->cy - 1))
                p->st ^= 2;
            else
                go(p, UP);
        } else {
            if (DEEP(p) == 0x30 && lizard_stops(p, p->cy + 1))
                p->st ^= 2;
            else
                go(p, DOWN);
        }
        p->st ^= 1;
    }
}

/* ---- skeletons ----
 * One that walks looks for Fred's row, one that climbs for his column. */

static uint8_t skeleton_beat = 1;

static void skeletons_move(void)
{
    uint8_t n, way, own, his, back;
    thing_t *p = first_of[SKELETON];

    if (!count_of[SKELETON])
        return;
    for (n = count_of[SKELETON]; n; --n, ++p) {
        way = WAY(p);
        if ((p->st & 0x7C) == 0x10) {
            if (way < UP) {
                own = p->cy;
                his = fred.y / 5;
            } else {
                own = p->cx;
                his = fred.x >> 2;
            }
            if (own != his) {
                back = way == LEFT || way == DOWN ? own < his : his < own;
                turn(p, !back);
            } else if (wall_ahead(p))
                turn(p, rnd() & 1);
            way = WAY(p);
        }
        go(p, way);
        if (way >= UP) {
            p->pic = 6 + skeleton_beat;
            p->st |= STEP;
        } else if (way == LEFT)
            p->pic = p->pic ? 0 : p->st & 8 ? 2 : 1;
        else
            p->pic = p->pic != 3 ? 3 : p->st & 8 ? 4 : 5;
    }
    skeleton_beat ^= 1;
}

void things_move(void)
{
    rats_move();
    drops_move();
    ghosts_move();
    mummies_move();
    bats_move();
    lizards_move();
    skeletons_move();
}
