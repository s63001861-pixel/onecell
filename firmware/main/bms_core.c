#include <string.h>
#include "bms_core.h"
#include "protection.h"
#include "balance_logic.h"

/* Generic LFP rest curve (LFP). */
static const int16_t ocv_mv[] = {2500,3000,3200,3250,3280,3300,3310,3320,3330,3350,3600};
int bms_soc_from_ocv(int mv)
{
    if (mv <= ocv_mv[0]) return 0;
    for (int i = 1; i < 11; i++)
        if (mv <= ocv_mv[i])
            return (i - 1) * 100 + (mv - ocv_mv[i-1]) * 100 / (ocv_mv[i] - ocv_mv[i-1]);
    return 1000;
}

void bms_init(bms_t *b) { memset(b, 0, sizeof *b); b->active = -1; }

int bms_weakest(const bms_t *b)
{
    int w = 0;
    for (int i = 1; i < NCELLS; i++)
        if (b->soc_x10[i] < b->soc_x10[w] ||
            (b->soc_x10[i] == b->soc_x10[w] && b->mv[i] < b->mv[w])) w = i;
    return w;
}

static void soc_update(bms_t *b, int64_t dt_ms)
{
    if (!b->soc_valid) {       /* first sample: rough guess from voltage */
        for (int i = 0; i < NCELLS; i++) b->soc_x10[i] = bms_soc_from_ocv(b->mv[i]);
        b->soc_valid = true;
        return;
    }
    b->charge_mams += (int64_t)b->current_ma * dt_ms;
    const int64_t step = (int64_t)CELL_CAPACITY_MAH * 3600;   /* mA*ms per 0.1 % */
    int32_t d = (int32_t)(b->charge_mams / step);
    b->charge_mams -= d * step;
    for (int i = 0; i < NCELLS; i++) {
        int32_t s = b->soc_x10[i] + d;
        s = s < 0 ? 0 : s > 1000 ? 1000 : s;
        if (b->mv[i] >= SOC_FULL_MV && b->current_ma >= 0) s = 1000;
        if (b->mv[i] <= CELL_UV_MV) s = 0;
        b->soc_x10[i] = s;
    }
}

/* Passive: bleed the highest cell near the top. Cell 8 is VC16, so bit 15. */
static uint16_t passive_mask(const int16_t *mv)
{
    int lo = 0, hi = 0;
    for (int i = 1; i < NCELLS; i++) {
        if (mv[i] < mv[lo]) lo = i;
        if (mv[i] > mv[hi]) hi = i;
    }
    if (mv[hi] < BAL_TOP_MV || mv[hi] - mv[lo] < BAL_START_DELTA_MV) return 0;
    return (uint16_t)(1u << (hi == NCELLS - 1 ? 15 : hi));
}

bms_out_t bms_step(bms_t *b, int64_t now, bool comm_ok, const int16_t *mv,
                   int16_t current_ma, int16_t temp_dc)
{
    bms_out_t off = { .select_cell = -1, .fets_off = true, .bleed_mask = 0 };
    if (!comm_ok) {
        b->comm_errors++;
        b->state = BMS_COMM_LOST; b->active = -1; b->bleed_mask = 0;
        b->changed_ms = now;
        return off;
    }
    memcpy(b->mv, mv, sizeof b->mv);
    b->current_ma = current_ma; b->temp_dc = temp_dc;
    b->faults |= protection_check(mv, NCELLS, temp_dc, current_ma > CHG_DETECT_MA);
    soc_update(b, b->last_ms ? now - b->last_ms : 0);
    b->last_ms = now;

    if (b->faults) {
        b->state = BMS_FAULT; b->active = -1; b->bleed_mask = 0;
        return off;
    }
    if (b->state == BMS_COMM_LOST) { b->state = BMS_REST; b->changed_ms = now; }

    if (b->state == BMS_REST && now - b->changed_ms >= BAL_REST_MS) {
        /* voltages were measured with both balancers off */
        b->active = balance_pick(mv, NCELLS, b->faults);
        b->bleed_mask = passive_mask(mv);
        if (b->active >= 0) b->bleed_mask = 0;   /* one method at a time */
        if (b->active >= 0 || b->bleed_mask) { b->state = BMS_BALANCE; b->changed_ms = now; }
    } else if (b->state == BMS_BALANCE && now - b->changed_ms >= BAL_ON_MS) {
        b->state = BMS_REST; b->active = -1; b->bleed_mask = 0; b->changed_ms = now;
    }
    /* FETs stay off after COMM_LOST until a reset (see bms_app). */
    return (bms_out_t){ .select_cell = b->active, .fets_off = b->comm_errors > 0,
                        .bleed_mask = b->bleed_mask };
}

static void le16(uint8_t *p, int v) { p[0] = v & 0xFF; p[1] = (v >> 8) & 0xFF; }

void bms_can_frame(const bms_t *b, int n, uint8_t counter, uint32_t *id, uint8_t d[8])
{
    memset(d, 0, 8);
    *id = 0x100 + n;
    if (n < 2) {
        for (int i = 0; i < 4; i++) le16(d + 2*i, b->mv[4*n + i]);
    } else if (n == 2) {
        int w = bms_weakest(b);
        le16(d, b->current_ma); le16(d + 2, b->temp_dc); le16(d + 4, b->soc_x10[w]);
        d[6] = b->faults; d[7] = b->state;
    } else {
        int lo = b->mv[0], hi = b->mv[0];
        for (int i = 1; i < NCELLS; i++) {
            if (b->mv[i] < lo) lo = b->mv[i];
            if (b->mv[i] > hi) hi = b->mv[i];
        }
        d[0] = bms_weakest(b) + 1; d[1] = counter; le16(d + 2, lo); le16(d + 4, hi);
        d[6] = b->active + 1;
    }
}
