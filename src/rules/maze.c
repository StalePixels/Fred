/* A new level: the maze, and the place of everything in it. */
#include "rules/rules.h"
#include "rules/inside.h"

static uint8_t *cell_at(uint8_t x, uint8_t y)
{
    return maze + ((uint16_t)(y >> 3) << 8 | (uint8_t)(y << 5) | x);
}

uint8_t blocked(uint8_t x, uint8_t y)
{
    uint8_t c = cell(x, y);

    return IS_WALL(c);
}

uint8_t rnd(void) { return random_byte(++random_at); }

/* ---- the maze ---- */

BANK_ARRAY(uint8_t, path, 512);          /* the cells with a choice: x and y */

static void step(uint8_t *at, uint8_t way)
{
    at[way >> 1] += way & 1 ? -1 : 1;
}

static uint8_t stone_there(const uint8_t *at)
{
    return at[0] && at[1] && at[0] < 32 && at[1] < 32 && *cell_at(at[0], at[1]);
}

static void carve(void)
{
    uint8_t at[2], to[2], ways, n, way;
    uint16_t top = 0;

    at[0] = at[1] = 15;
    *cell_at(15, 15) = 0;
    for (;;) {
        ways = n = 0;
        for (way = 4; way--;) {
            to[0] = at[0];
            to[1] = at[1];
            ways <<= 1;
            step(to, way);
            if (!stone_there(to))
                continue;
            step(to, way);
            if (stone_there(to)) {
                ++ways;
                ++n;
            }
        }
        if (!n) {                       /* back to the last place with a choice */
            if (!top)
                return;
            --top;
            at[0] = path[top * 2];
            at[1] = path[top * 2 + 1];
            continue;
        }
        if (n != 1) {
            path[top * 2] = at[0];
            path[top * 2 + 1] = at[1];
            ++top;
        }
        do
            way = rnd() & 3;
        while (!(ways >> way & 1));
        step(at, way);
        *cell_at(at[0], at[1]) = 0;
        step(at, way);
        *cell_at(at[0], at[1]) = 0;
    }
}

/* A rope in each shaft. */
static void ropes(void)
{
    uint8_t x, y;
    uint8_t *p;

    for (x = 1; x != 33; x += 2)
        for (y = 1; y != 31; y += 2) {
            p = cell_at(x, y);
            if (p[32])
                continue;
            p[32] = ROPE;
            *p = *p == ROPE_END ? ROPE : ROPE_TOP;
            if (!p[64])
                p[64] = ROPE_END;
        }
}

static void maze_new(void)
{
    uint16_t n, at = random_at;
    uint8_t c;
    uint8_t *p = maze;

    for (n = 1056; n; --n) {
        do
            c = random_byte(++at) & 3;
        while (!c);
        *p++ = c;
    }
    carve();
    ropes();
    do {
        fred.x = rnd() & 0x1F;
    } while (cell(fred.x, 31));
    fred.x <<= 2;
    fred.y = 155;
    for (n = 0; n != 12; ++n)
        maze[0x500 + (n >> 2) * 32 + (n & 3)] = cage[n];
}

/* ---- to place things ---- */

/* Two random numbers: a row, but not 31, and a column. The original reads the
 * second with no step, so it is also the first of the next try. */
static uint8_t try_x, try_y;

static void try_place(void)
{
    do
        try_y = rnd() & 0x1F;
    while (try_y == 31);
    try_x = random_byte(random_at + 1) & 0x1F;
}

static uint8_t rope_at(uint8_t x, uint8_t y) { return cell(x, y) >= ROPE_TOP; }

/* The conditions of each kind. */
static uint8_t fits(uint8_t kind)
{
    uint8_t x = try_x, y = try_y;

    switch (kind) {
    case RAT:                           /* a floor of three stones */
        return !blocked(x, y) && !blocked(x - 1, y) && blocked(x - 1, y + 1) && blocked(x, y + 1) &&
               blocked(x + 1, y + 1) && !blocked(x + 1, y);
    case DROP:                          /* a stone above and below, no rope beside */
        return blocked(x, y - 1) && !blocked(x, y) && blocked(x, y + 1) && !rope_at(x + 1, y) && !rope_at(x - 1, y);
    case LIZARD:                        /* a rope between two stones */
        return rope_at(x, y) && blocked(x - 1, y) && blocked(x + 1, y);
    case SKELETON:
        return !cell(x, y);
    }
    return !blocked(x, y);
}

static void put(thing_t *p, uint8_t across, uint8_t down)
{
    p->cx = try_x;
    p->cy = try_y;
    p->x = (try_x << 2) + across;
    p->y = try_y * 5 + down;
}

void mummy_place(thing_t *p)
{
    do {
        try_y = rnd() & 0x0F;           /* the upper half */
        try_x = random_byte(random_at + 1) & 0x1F;
    } while (cell(try_x, try_y));
    put(p, 0, 1);
    p->st = rnd() & 1 | 0x10;
    p->cx |= p->st & 1 ? 0x80 : 0x20;
}

/* Where in the cell a kind starts, and its first state: of a random number, and
 * always. */
static const uint8_t starts_room[KINDS * 4] = {
    0, 4, 0, 0,  1, 0, 3, 0,  0, 1, 0x83, 0x10,  0, 1, 0, 0,
    0, 0, 0x83, 0,  0, 0, 0, 2,  0, 1, 0, 0x10
};
BANK_TABLE(uint8_t, starts);

void things_place(void)
{
    uint8_t n, kind;
    const uint8_t *s;
    thing_t *p;

    for (kind = 0; kind != KINDS; ++kind) {
        s = starts + kind * 4;
        for (p = first_of[kind], n = count_of[kind]; n; --n, ++p) {
            if (kind == MUMMY) {
                mummy_place(p);
                continue;
            }
            do
                try_place();
            while (!fits(kind));
            put(p, s[0], s[1]);
            p->st = s[3];
            if (s[2])
                p->st |= rnd() & s[2];
            p->pic = 0;
        }
    }
}

/* An item belongs to a level from this one on. */
static const uint8_t item_from[8] = { 0, 0, 2, 3, 0, 0, 4, 0 };

void items_place(void)
{
    uint8_t n, kind;
    item_t *p = items;

    for (n = items_n; n; --n, ++p) {
        do
            try_place();
        while (cell(try_x, try_y));
        p->x = (try_x << 2) + 1;
        p->y = try_y * 5 + 3;
        kind = n >= 16 ? ITEM_BULLETS : n - 1;
        while (kind >= 8 || level < item_from[kind])
            kind = random_byte(random_at++) & 7;
        p->kind = kind;
    }
}

/* ---- the level ---- */

void game_new(void)
{
    uint8_t n;

    for (n = 0; n != 6; ++n)
        score[n] = 0;
    level = 0;
    level_row = 0;
    fred.life = 15;
}

void level_new(void)
{
    const uint8_t *p;

    treasures = 0;
    maze_new();
    if (++level_row == 7)
        level_row = 1;
    p = level_things[level_row - 1];
    count_of[DROP] = p[0];
    count_of[RAT] = p[1];
    count_of[GHOST] = p[2];
    count_of[LIZARD] = p[3];
    count_of[MUMMY] = p[4];
    count_of[BAT] = p[5];
    count_of[SKELETON] = p[6];
    items_n = p[7];
    do
        exit_x = rnd() & 0x1F;
    while (cell(exit_x, 1));
    *cell_at(exit_x, 1) = ROPE_END;
    ++level;
    things_place();
    items_place();
    fred.pic = PIC_LEFT;
    fred.raised = 0;
    fred.jump = 0;
    fred.drift = 0;
    fred.rope = 0;
    fred.hurt = 0;
    fred.bullets = 6;
    flash = 0;
    map_asked = 0;
}

static const uint8_t least_room[8] = { 1, 1, 1, 0, 0, 0, 0, 0 };
static const uint8_t most_room[8] = { 60, 60, 30, 60, 30, 40, 30, 40 };
BANK_TABLE(uint8_t, least);
BANK_TABLE(uint8_t, most);

void own_level(void)
{
    uint8_t n;
    uint8_t *p = level_things[0];

    p[7] += 16;
    for (n = 0; n != 8; ++n) {
        if (p[n] < least[n])
            p[n] = least[n];
        if (p[n] > most[n])
            p[n] = most[n];
    }
    level_row = 0;
}
