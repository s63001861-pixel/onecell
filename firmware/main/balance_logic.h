#pragma once
#include <stdint.h>
/* Returns index of the cell to charge, or -1 for none. */
int balance_pick(const int16_t *mv, int n, uint32_t faults);
