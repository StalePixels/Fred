/* The pass: Fred, the bullet, what touches what, and the score. */
#include "rules/rules.h"
#include "rules/inside.h"

/* The size of a kind in characters, and where it counts as seen: from `left`
 * characters before Fred and `up` above him, `wide` and `high` places. */
typedef struct { uint8_t left, wide, up, high, w, h; } shape_t;

static const shape_t shapes_room[KINDS] = {
    { 10, 26,  8, 22, 2, 1 },       /* rat */
    { 10, 26,  8, 22, 2, 1 },       /* drop */
    { 11, 27, 11, 25, 3, 4 },       /* ghost */
    { 11, 27, 11, 25, 3, 4 },       /* mummy */
    { 11, 27,  9, 23, 3, 2 },       /* bat */
    {  9, 25,  9, 23, 1, 2 },       /* lizard */
    { 12, 28, 11, 25, 4, 4 },       /* skeleton */
};
BANK_TABLE(shape_t, shapes);

/* Which of the 16 characters under Fred have an enemy as the last thing. */
static uint16_t danger;
/* Which of the 3 x 2 characters of the bullet nothing covers yet: bits 0 to 2 are
 * its upper row, 3 to 5 the lower. */
static uint8_t bullet_bare;

/* ---- the score ---- */

void score_add(uint8_t n, uint8_t digit)
{
    uint8_t *p;

    for (; n; --n) {
        p = score + digit;
        while (*p >= 9) {
            *p-- = 0;
            if (p < score)          /* the original goes on into other data */
                break;
        }
        if (p >= score)
            ++*p;
    }
}

uint8_t level_bonus(void)
{
    /* A fault of the original: it takes the number of treasures, changes it to
     * BCD where the low digit is above 9, and then counts that in binary. */
    uint8_t n = treasures;

    if ((n & 15) > 9)
        n += 6;
    score_add(5, 2);
    fred.life = fred.life + 2 >= 16 ? 15 : fred.life + 2;
    score_add(n, 2);
    return n;
}

/* ---- Fred ---- */

static void step_side(uint8_t way)      /* 1 left, 2 right */
{
    uint8_t rest = (way == 1 ? PIC_LEFT : PIC_RIGHT), part = fred.x & 3;

    fred.x += way == 1 ? -1 : 1;
    fred.moved = 1;
    if (fred.drift != way)
        fred.pic = fred.pic != rest ? rest : part & 2 ? rest + 1 : rest + 2;
}

static void leap(uint8_t passes, uint8_t way)
{
    fred.jump = passes;
    fred.drift = way;
    fred.raised = 1;
    fred.pic = way == 1 ? PIC_LEFT + 1 : PIC_RIGHT + 1;
    fred.rope = 0;
}

static void go_side(uint8_t way)
{
    uint8_t cx = (fred.x >> 2) + (way == 1 ? -1 : 1), cy = fred.y / 5, c;

    /* To turn takes a pass. */
    if (fred.pic >= PIC_ROPE_R) {
        if (way == 1 && fred.pic < PIC_ROPE_L) {
            fred.pic = PIC_ROPE_L;
            return;
        }
        if (way == 2 && fred.pic >= PIC_ROPE_L) {
            fred.pic = PIC_ROPE_R;
            return;
        }
    } else if (way == 1 ? fred.pic >= PIC_RIGHT : fred.pic < PIC_RIGHT) {
        fred.pic = way == 1 ? PIC_LEFT : PIC_RIGHT;
        return;
    }
    if (fred.y % 5)
        return;
    if (!(fred.x & 3)) {
        c = cell(cx, cy);
        if (c && !IS_ROPE(c))
            return;
        if (cell(cx, cy + 1) >= ROPE_TOP) {     /* a hole: he jumps over it */
            leap(4, way);
            step_side(way);
            return;
        }
    }
    if (fred.rope)
        leap(3, way);
    step_side(way);
}

static void go_up(void)
{
    uint8_t c;

    if (!fred.rope) {
        fred.jump = 3;
        fred.pic = fred.pic < PIC_RIGHT ? PIC_LEFT + 1 : PIC_RIGHT + 1;
        fred.raised = 1;
        fred.moved = 1;
        return;
    }
    if (fred.x & 3)
        return;
    if (!(fred.y % 5)) {
        c = cell(fred.x >> 2, fred.y / 5 - 1);
        if (c && !IS_ROPE(c))
            return;
    }
    climb_out();
}

void climb_out(void)
{
    --fred.y;
    fred.pic ^= 1;
    fred.moved = 1;
}

static void go_down(void)
{
    if (fred.x & 3)
        return;
    if (!(fred.y % 5) && !IS_ROPE(cell(fred.x >> 2, fred.y / 5 + 1)))
        return;
    ++fred.y;
    fred.pic ^= 1;
    fred.moved = 1;
}

static void stand(void)
{
    if (fred.pic < PIC_RIGHT)
        fred.pic = PIC_LEFT;
    else if (fred.pic < PIC_ROPE_R)
        fred.pic = PIC_RIGHT;
    else
        fred.pic = fred.pic < PIC_ROPE_L ? PIC_ROPE_R : PIC_ROPE_L;
}

static void fred_move(uint8_t keys)
{
    fred.moved = 0;
    if (fred.jump) {
        if (fred.drift)
            step_side(fred.drift);
        if (!--fred.jump) {
            noise |= NOISE_WALK;
            fred.raised = 0;
            stand();
        } else if (fred.jump == 1 && !(fred.x & 3) && IS_ROPE(cell(fred.x >> 2, fred.y / 5))) {
            fred.rope = 1;
            fred.jump = 0;
            fred.drift = 0;
            fred.pic = fred.pic < PIC_RIGHT ? PIC_ROPE_R : PIC_ROPE_L;
        }
        return;
    }
    fred.drift = 0;
    if (keys & (KEY_UP | KEY_DOWN)) {
        if (keys & KEY_UP)
            go_up();
        else
            go_down();
        if (fred.moved)
            noise |= fred.jump && keys & KEY_UP ? NOISE_JUMP : NOISE_STEP;
    } else if (keys & (KEY_LEFT | KEY_RIGHT)) {
        go_side(keys & KEY_LEFT ? 1 : 2);
        if (fred.moved) {
            if (fred.jump)
                noise |= NOISE_JUMP;
            else if (fred.pic == PIC_LEFT || fred.pic == PIC_RIGHT)
                noise |= NOISE_WALK;
        }
    }
    if (!fred.moved)
        stand();
}

/* ---- the bullet ---- */

static void bullet_gone(void)
{
    bullet.on = 0;
    if (fred.bullets)               /* it counts when it ends */
        --fred.bullets;
}

/* Is the character at x, y a part of a stone? */
static uint8_t stone_at(uint8_t x, uint8_t y)
{
    uint8_t cx = x >> 2, cy = y / 5;

    if (x >= 128)
        return x < 132 && y < 165;
    return y < 165 && IS_WALL(cell(cx, cy));
}

static void bullet_seen(void)
{
    if ((uint8_t)(bullet.x - fred.x + 11) >= 27 || (uint8_t)(bullet.y - fred.y + 9) >= 23) {
        bullet_gone();
        return;
    }
    bullet_bare = 63;
}

static void bullet_wall(void)
{
    uint8_t x = bullet.x + 2, y = bullet.y;

    /* A fault of the original: its picture of the maze is 32 characters wide, and
     * what is right of that is read from the left end of the next line. */
    if ((uint8_t)(x - (fred.x & 0xFC) + 12) >= 32) {
        x -= 32;
        ++y;
    }
    if (bullet.on && (stone_at(bullet.x, bullet.y) || stone_at(x, y)))
        bullet_gone();
}

/* A thing of w x h characters at x, y covers the bullet. Returns what it covers. */
static uint8_t bullet_cover(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    uint8_t bits, bx = bullet.x - x, by = bullet.y - y, covered = 0;

    if (by >= h && by != 0xFF)
        return 0;
    for (bits = 1; bits != 8; bits <<= 1, ++bx)
        if (bx < w) {
            if (by < h)
                covered |= bits;
            if ((uint8_t)(by + 1) < h)
                covered |= bits << 3;
        }
    covered &= bullet_bare;
    bullet_bare &= ~covered;
    return covered;
}

static void fire(void)
{
    if (fred.rope || bullet.on || !fred.bullets)
        return;
    bullet.y = fred.y + (fred.raised ? 1 : 2);
    bullet.left = fred.pic < PIC_RIGHT;
    bullet.x = bullet.left ? fred.x - 3 : fred.x + 4;
    bullet.on = 1;
    bullet_seen();
    bullet_wall();
    if (bullet.on)
        flash = 1;
    else
        bullet_bare = 0;
}

/* ---- what touches what ---- */

/* The things lie over the bullet and over each other in the order of their
 * kinds. Only the top one counts, for Fred and for the bullet. */
static void things_lay(void)
{
    uint8_t kind, n, dx, dy, y;
    uint8_t left, wide, up, high, w, h, fy = fred.y + !fred.raised;
    uint16_t row;
    const thing_t *q;
    thing_t *p;
    const shape_t *s = shapes;

    danger = 0;
    for (kind = 0; kind != KINDS; ++kind, ++s) {
        seen_of[kind] = 0;
        n = count_of[kind];
        if (!n)
            continue;
        left = fred.x - s->left;
        wide = s->wide;
        up = fred.y - s->up;
        high = s->high;
        w = s->w;
        h = s->h;
        for (p = first_of[kind]; n; --n, ++p) {
            q = p;
            if ((uint8_t)(q->y - up) >= high || (uint8_t)(q->x - left) >= wide)
                continue;
            /* the bullet */
            ++seen_of[kind];
            p->shot = bullet_bare && bullet_cover(p->x, p->y, w, h) & 7;
            /* Fred, 4 x 4 characters */
            dx = p->x - fred.x + 3;
            dy = p->y - fy + 3;
            if (dx >= 7 || dy >= 7)
                continue;
            row = ((1 << w) - 1);
            row = dx < 3 ? row >> (3 - dx) : row << (dx - 3);
            row &= 15;
            for (y = 0; y != h; ++y, ++dy)
                if (dy >= 3 && dy < 7)
                    danger |= row << ((dy - 3) * 4);
        }
    }
}

/* A puff covers an enemy. */
static void puffs_lay(void)
{
    uint8_t n, x, y, px, py, fy = fred.y + !fred.raised;
    const puff_t *p = puffs;

    for (n = PUFFS_MAX; n; --n, ++p) {
        if (!(p->step & 0x80) || (uint8_t)(p->x + 1 - fred.x + 9) >= 25 || (uint8_t)(p->y - fred.y + 9) >= 23)
            continue;
        if (bullet_bare)
            bullet_cover(p->x, p->y, 3, 2);
        for (y = 0, py = p->y - fy; y != 2; ++y, ++py)
            for (x = 0, px = p->x - fred.x; x != 3; ++x, ++px)
                if (px < 4 && py < 4)
                    danger &= ~((uint16_t)1 << (py * 4 + px));
    }
}

void puff_new(uint8_t x, uint8_t y)
{
    uint8_t n;
    puff_t *p = puffs;

    for (n = PUFFS_MAX; n; --n, ++p)
        if (!(p->step & 0x80)) {
            p->x = x;
            p->y = y + 1;
            p->step = 0x83;
            return;
        }
}

static uint8_t hit;                 /* the bullet found something in this pass */

/* A ghost turns round. A mummy, a bat and a skeleton go up in a puff: the mummy
 * comes back in another place, the others sit in the cage from then on. */
static void ghosts_shot(void)
{
    uint8_t n;
    thing_t *p = first_of[GHOST];

    for (n = count_of[GHOST]; n; --n, ++p)
        if (p->shot) {
            p->st ^= 1;
            hit = 1;
        }
}

static void others_shot(uint8_t kind)
{
    uint8_t n;
    thing_t *p = first_of[kind];

    for (n = count_of[kind]; n; --n, ++p) {
        if (!p->shot)
            continue;
        p->shot = 0;
        hit = 1;
        puff_new(p->x, p->y);
        if (kind == MUMMY) {
            p->cx = p->cx & 0x1F | MUMMY_GONE;
            continue;
        }
        p->cx = 1;
        p->cy = 41;
        p->x = 4;
        p->y = 205;
        p->st = 0;
        if (kind == SKELETON) {
            p->y = 206;
            p->st = 0x10;
            p->pic = 0;
        }
    }
}

/* ---- the items ---- */

static const uint8_t worth[8][2] = {        /* how many, in which digit */
    { 0, 0 }, { 0, 0 }, { 8, 3 }, { 1, 2 }, { 0, 0 }, { 5, 3 }, { 15, 3 }, { 5, 3 }
};

static uint8_t item_touched(const item_t *p)
{
    uint8_t dx = p->x - fred.x, dy = p->y - fred.y - !fred.raised;

    if ((uint8_t)(p->x - fred.x + 10) >= 26 || (uint8_t)(p->y - fred.y + 9) >= 23)
        return 0;
    if ((uint8_t)(dx + 1) < 5 && (uint8_t)(dy + 1) < 5)
        return 1;
    /* A bullet takes an item too, where no enemy covers it. */
    return bullet_bare && bullet_cover(p->x, p->y, 2, 2);
}

static void items_take(void)
{
    uint8_t n;
    item_t *p = items;

    for (n = items_n; n; --n, ++p)
        if (!(p->kind & ITEM_TAKEN) && item_touched(p)) {
            noise |= NOISE_ITEM;
            n = p->kind;
            p->kind |= ITEM_TAKEN;
            if (n == ITEM_MAP)
                map_asked = 1;
            else if (n == ITEM_LIFE)
                fred.life = fred.life + 2 >= 16 ? 15 : fred.life + 2;
            else if (n == ITEM_BULLETS)
                fred.bullets = 6;
            else {
                score_add(worth[n][0], worth[n][1]);
                ++treasures;
            }
            return;
        }
}

/* ---- the time ---- */

/* The original has no clock: a pass takes as long as its work. These are its
 * times, from docs/map.md: for a pass, then for each thing and for each one
 * that it draws, in 1/2048 of a frame. */
#define PASS_BASE   2434            /* 1/256 of a frame */
#define PASS_CELL   350             /* Fred comes to another cell of the maze */
#define PASS_MAP    3297            /* the map is drawn */

static const uint8_t time_each_room[KINDS] = { 28, 18, 62, 59, 56, 41, 84 };
BANK_TABLE(uint8_t, time_each);
static const uint8_t time_seen_room[KINDS] = { 0, 44, 164, 131, 89, 13, 194 };
BANK_TABLE(uint8_t, time_seen);
static uint8_t was_x, was_y;

uint16_t pass_time(void)
{
    uint16_t t = items_n * 19;
    uint8_t kind, x = fred.x >> 2, y = fred.y / 5;

    for (kind = 0; kind != KINDS; ++kind)
        t += (uint16_t)time_each[kind] * count_of[kind] + (uint16_t)time_seen[kind] * seen_of[kind];
    t = (t >> 3) + PASS_BASE;
    if (x != was_x || y != was_y)
        t += PASS_CELL;
    was_x = x;
    was_y = y;
    return t;
}

/* ---- the pass ---- */

uint8_t pass_play(uint8_t keys)
{
    flash = 0;
    bullet_bare = 0;
    hit = 0;
    fred_move(keys);
    if (bullet.on)
        bullet_seen();
    if (keys & KEY_FIRE)
        fire();
    things_lay();
    puffs_lay();
    ghosts_shot();
    bullet_wall();
    if (fred.hurt)
        --fred.hurt;
    else if (danger & fred_solid[fred.pic - PIC_LEFT]) {
        if (fred.life == 1)
            return PASS_DEAD;
        --fred.life;
        fred.hurt = 5;
        noise |= NOISE_HURT;
    }
    if (flash)
        noise |= NOISE_SHOT;
    return PASS_ON;
}

uint8_t pass_end(void)
{
    uint8_t n;
    puff_t *p;

    noise = 0;
    items_take();
    others_shot(SKELETON);
    others_shot(MUMMY);
    others_shot(BAT);
    if (hit) {
        bullet_gone();
        score_add(2, 3);
    }
    things_move();
    if (bullet.on)
        bullet.x += bullet.left ? -3 : 3;
    if (fred.rope && fred.x >> 2 == exit_x && !(fred.x & 3) && fred.y / 5 == 1)
        return PASS_OUT;
    for (n = PUFFS_MAX, p = puffs; n; --n, ++p) {
        if ((p->step & 3) == 2)
            p->step = 3;
        else
            p->step = p->step + 1 & 3 | p->step & 0x80;
    }
    random_at &= 0x3FFF;
    return PASS_ON;
}
