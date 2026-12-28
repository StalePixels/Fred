/* What the files of the rules share. */
#ifndef INSIDE_H
#define INSIDE_H

#include "rules/rules.h"

uint8_t rnd(void);                  /* the next byte of the ROM */
uint8_t blocked(uint8_t x, uint8_t y);  /* a stone */
void things_move(void);
void things_place(void);
void items_place(void);

#endif
