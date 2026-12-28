/* Arrays in a 16K bank.
 *
 * WORKAROUND(z88dk bank-array-integer-range): the plain forms are
 *     static type name[size];
 *     static const type name[] = { ... };
 * An array in a bank makes z80asm warn "integer range" where the code takes the high
 * byte of its address. Through a pointer it does not. */
#ifndef BANK_H
#define BANK_H

/* A place in page 43, which main.c maps at 0x2000 when the start-up has read all
 * files. Main memory is too small for these. On another computer they are plain. */
#ifdef __SDCC
#define LOW_RAM(address) __at (address)
#else
#define LOW_RAM(address)
#endif
#define LOW_MAZE      0x2000        /* 1376 bytes */
#define LOW_THINGS    0x2600        /* 2170 */
#define LOW_SPRITES   0x2F00        /* 500 */
#define LOW_WAVE      0x3400        /* 1024 */

#define BANK_ARRAY(type, name, size) \
    static type name##_room[size]; \
    static type *name = name##_room

/* After  static const type name_room[] = { ... }; */
#define BANK_TABLE(type, name) static const type *name = name##_room

#endif
