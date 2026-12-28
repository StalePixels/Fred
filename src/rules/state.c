/* The state of the rules, and cell: in main memory, for the rules and the view. */
#include "rules/rules.h"

LOW_RAM(LOW_MAZE) uint8_t maze[MAZE_SIZE];
uint8_t exit_x;
fred_t fred;
uint16_t fred_solid[10];
LOW_RAM(LOW_THINGS) thing_t things[THINGS_MAX];
thing_t *const first_of[KINDS] = {
    things, things + 60, things + 120, things + 150, things + 180, things + 220, things + 280
};
uint8_t count_of[KINDS];
uint8_t seen_of[KINDS];
item_t items[ITEMS_MAX];
uint8_t items_n;
puff_t puffs[PUFFS_MAX];
bullet_t bullet;
uint8_t flash;
uint8_t level, level_row;
uint8_t level_things[6][8];
uint8_t cage[12];
uint8_t treasures;
uint8_t score[6];
uint8_t map_asked;
uint8_t noise;
uint16_t random_at;

/* The original adds the column to the address of the row with OR, and never checks it.
 * So a column of 32 or more is another cell of the same rows. */
uint8_t cell(uint8_t x, uint8_t y)
{
    return y < 43 ? maze[(uint16_t)(y >> 3) << 8 | (uint8_t)(y << 5) | x] : 0;
}
