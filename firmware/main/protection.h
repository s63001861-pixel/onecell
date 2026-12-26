#pragma once
#include <stdint.h>
enum { F_UV = 1, F_OV = 2, F_HOT = 4, F_COLD_CHG = 8, F_SENSOR = 16 };
uint32_t protection_check(const int16_t *mv, int n, int16_t temp_dc, int charging);
