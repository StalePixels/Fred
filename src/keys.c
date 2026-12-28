/* The keys and the joystick. */
#include <stdint.h>
#include <z80.h>

#include "input/input.h"
#include "game.h"

uint8_t control;
uint8_t keys[5][2];

#define KEYS_AT  0x7D60         /* of the original: a row and a bit for each of the five */

void keys_first(void)
{
    uint8_t n;

    for (n = 0; n != 5; ++n) {
        keys[n][0] = orig8(KEYS_AT + n * 2);
        keys[n][1] = orig8(KEYS_AT + 1 + n * 2);
    }
}

uint8_t row_read(uint8_t high) { return (uint8_t)~z80_inp((uint16_t)high << 8 | 0xFE) & 0x1F; }

uint8_t keys_read(void)
{
    uint8_t n, bit = 1, k = 0;

    if (control) {
        n = sp_joy1_read();             /* right, left, down, up, fire */
        return (n & 8 ? KEY_UP : 0) | (n & 4 ? KEY_DOWN : 0) | (n & 2 ? KEY_LEFT : 0) | (n & 1 ? KEY_RIGHT : 0) |
               (n & 16 ? KEY_FIRE : 0);
    }
    for (n = 0; n != 5; ++n, bit <<= 1)
        if (row_read(keys[n][0]) & keys[n][1])
            k |= bit;
    return k;
}
