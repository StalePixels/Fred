/* The rules on this computer: plays a game, writes its keys and its state.
 *
 * host ROM TAPE KEYS SEEDS ROW LEVEL PASSES PLAYER > LOG
 *   KEYS    the file to write: a byte for each pass
 *   SEEDS   the place in the ROM where the random numbers of each level start,
 *           with commas
 *   ROW     0 to 5, the line of the table of levels. LEVEL its number
 *   PLAYER  0 goes to the way out, 1 to a random item and then on, 2 only
 *           random keys, 3 stands and shoots, 4 goes to the way out and shoots
 *           at what is in front of it */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rules/rules.h"

static uint8_t rom[16384], tape[65536];
uint8_t random_byte(uint16_t at) { return rom[at & 0x3FFF]; }

static uint32_t r32 = 1;
static unsigned chance(unsigned n) { r32 = r32 * 1103515245u + 12345u; return (r32 >> 16) % n; }

static uint8_t dist[1024];

static void paths(int tx, int ty)
{
    static uint16_t q[1024];
    int a = 0, b = 0, x, y, i;
    static const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };

    memset(dist, 255, sizeof dist);
    dist[ty * 32 + tx] = 0;
    q[b++] = ty * 32 + tx;
    while (a < b) {
        x = q[a] % 32; y = q[a] / 32; ++a;
        for (i = 0; i < 4; ++i) {
            int nx = x + dx[i], ny = y + dy[i];
            if (nx < 1 || ny < 1 || nx > 31 || ny > 31 || dist[ny * 32 + nx] != 255 || (cell(nx, ny) && cell(nx, ny) < 4))
                continue;
            dist[ny * 32 + nx] = dist[y * 32 + x] < 254 ? dist[y * 32 + x] + 1 : 254;
            q[b++] = ny * 32 + nx;
        }
    }
}

static int target = -1;

static uint8_t player(int kind)
{
    static uint8_t held, left;
    int x = fred.x >> 2, y = fred.y / 5, d;
    uint8_t k = 0;

    if (kind == 2 || chance(60) == 0) {
        if (!left) { held = 1 << chance(5); if (!chance(3)) held |= 16; left = 1 + chance(12); }
        --left;
        return held;
    }
    if (kind == 3)
        return chance(8) ? 16 : 1 << (2 + chance(2));
    if (kind == 4 && fred.bullets && !bullet.on && !fred.rope && !fred.jump) {
        int i;
        for (i = 180; i < 310; ++i) {       /* bats, lizards, skeletons, then mummies */
            const thing_t *p = things + (i < 280 && i >= 220 ? i - 70 : i);
            int dx = p->x - fred.x, line = fred.y + 2 - p->y;
            int n = (int)(p - things);
            if (n < 180 ? n - 150 >= count_of[MUMMY] : n < 220 ? n - 180 >= count_of[BAT] : n - 280 >= count_of[SKELETON]) continue;
            if (line < 0 || line > 3 || dx > 12 || dx < -12) continue;
            if ((dx > 0) == (fred.pic >= 13)) return 16;
            return dx > 0 ? 8 : 4;
        }
    }
    if (kind == 1 && target >= 0 && items[target].kind & ITEM_TAKEN) target = -1;
    if (kind == 1 && target < 0 && chance(4)) {
        int i;
        for (i = 0; i < 50 && target < 0; ++i) { int n = chance(items_n); if (!(items[n].kind & ITEM_TAKEN)) target = n; }
    }
    if (kind == 1 && target >= 0)
        paths(items[target].x >> 2, items[target].y / 5);
    else
        paths(exit_x, 1);
    d = dist[y * 32 + x];
    if (fred.x & 3)
        k = fred.pic < 13 || (fred.pic >= 18) ? 4 : 8;
    else if (fred.y % 5)
        k = chance(30) ? 1 : 2;
    else if (y > 1 && dist[(y - 1) * 32 + x] < d) k = 1;
    else if (y < 31 && dist[(y + 1) * 32 + x] < d) k = 2;
    else if (x > 0 && dist[y * 32 + x - 1] < d) k = 4;
    else if (dist[y * 32 + x + 1] < d) k = 8;
    else k = 1;
    if (!chance(6)) k |= 16;
    return k;
}

static void dump(char tag, int pass)
{
    int k, i;

    printf("%c %d %04x F %d %d %d %d %d %d %d %d %d B %d", tag, pass, random_at, fred.x, fred.y, fred.pic, fred.raised, fred.jump, fred.rope,
           fred.hurt, fred.life, fred.bullets, bullet.on);
    if (bullet.on) printf(" %d %d %d", bullet.x, bullet.y, bullet.left);
    printf(" S %d%d%d%d%d%d %d", score[0], score[1], score[2], score[3], score[4], score[5], treasures);
    for (k = 0; k < KINDS; ++k) {
        printf(" %c", "RDGMBLS"[k]);
        for (i = 0; i < count_of[k]; ++i) {
            thing_t *p = first_of[k] + i;
            printf("%02x%02x%02x%02x%02x", p->cx, p->cy, p->x, p->y, p->st);
            if (k == SKELETON) printf("%02x", p->pic);
        }
    }
    printf(" I ");
    for (i = 0; i < items_n; ++i) printf("%02x%02x%02x", items[i].x, items[i].y, items[i].kind);
    printf(" U ");
    for (i = 0; i < PUFFS_MAX; ++i) if (puffs[i].step & 0x80) printf("%02x%02x%02x", puffs[i].x + 1, puffs[i].y, puffs[i].step); else printf("-");
    printf("\n");
}

int main(int c, char **v)
{
    FILE *f, *keys;
    int i, j, k, pass = 0, passes = atoi(v[7]), kind = atoi(v[8]);
    char *seed = v[4];
    uint8_t *mem = tape + 475 - 0x4000;

    (void)c;
    f = fopen(v[1], "rb"); fread(rom, 1, 16384, f); fclose(f);
    f = fopen(v[2], "rb"); fread(tape, 1, 65536, f); fclose(f);
    keys = fopen(v[3], "wb");
    for (i = 0; i < 6; ++i) memcpy(level_things[i], mem + 0xAC35 + 24 * i, 8);
    memcpy(cage, mem + 0x8E49, 12);
    for (i = 0; i < 10; ++i)
        for (j = 0; j < 16; ++j)
            for (k = 0; k < 8; ++k)
                if (mem[0x9400 + (160 + i * 16 + j) * 8 + k]) fred_solid[i] |= 1 << j;
    r32 = atoi(v[5]) * 77 + kind + strtol(seed, 0, 0);
    game_new();
    level_row = atoi(v[5]);
    level = atoi(v[6]) - 1;
    for (;;) {
        random_at = strtol(seed, &seed, 0);
        level_new();
        target = -1;
        printf("L %d %d", level, exit_x);
        for (i = 0; i < 1056; ++i) printf(i & 31 ? "%d" : " %d", maze[i]);
        printf("\n");
        for (;;) {
            uint8_t key = player(kind), r;
            dump('P', pass);
            if (pass == passes) return 0;
            ++pass;
            fputc(key, keys);
            if (pass_play(key) == PASS_DEAD) { printf("DEAD\n"); return 0; }
            dump('V', pass - 1);        /* what the picture of this pass shows */
            printf("W %d %d %d\n", flash, exit_x, level_row);
            printf("N %02x\n", noise);
            r = pass_end();
            if (r == PASS_OUT) {
                for (i = 0; i < 4; ++i) climb_out();
                printf("OUT %02x\n", level_bonus());
                break;
            }
        }
        if (*seed++ != ',') return 0;
    }
}
