#include "protection.h"
#include "config.h"
/* Second layer only: the BQ76952 hardware protections are the first. */
uint32_t protection_check(const int16_t *mv, int n, int16_t temp_dc, int charging)
{
    uint32_t f = 0;
    for (int i = 0; i < n; i++) {
        if (mv[i] < 500 || mv[i] > 4500) f |= F_SENSOR;  /* open or broken wire */
        if (mv[i] < CELL_UV_MV) f |= F_UV;
        if (mv[i] > CELL_OV_MV) f |= F_OV;
    }
    if (temp_dc < TEMP_PLAUSIBLE_MIN_DC || temp_dc > TEMP_PLAUSIBLE_MAX_DC) f |= F_SENSOR;
    if (temp_dc > TEMP_MAX_DC) f |= F_HOT;
    if (charging && temp_dc < TEMP_CHG_MIN_DC) f |= F_COLD_CHG;
    return f;
}
