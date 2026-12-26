#include "balance_logic.h"
#include "config.h"
int balance_pick(const int16_t *mv, int n, uint32_t faults)
{
    if (faults || n <= 0) return -1;
    int lo = 0, hi = 0;
    for (int i = 1; i < n; i++) {
        if (mv[i] < mv[lo]) lo = i;
        if (mv[i] > mv[hi]) hi = i;
    }
    if (mv[hi] < BAL_TOP_MV) return -1;
    if (mv[hi] - mv[lo] < BAL_START_DELTA_MV) return -1;
    if (mv[lo] >= BAL_TARGET_MAX_MV) return -1;
    return lo;
}
