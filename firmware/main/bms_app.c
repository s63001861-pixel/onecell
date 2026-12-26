/* One control cycle: read the monitor, decide, drive outputs, report. */
#include "bms_app.h"
#include "bq76952.h"

void bms_app_step(bms_t *b, const bms_board_t *board, int64_t now)
{
    int16_t mv[NCELLS] = {0}, cur = 0, temp = 0;
    bool ok = bq_read_cells(mv) == ESP_OK && bq_read_current(&cur) == ESP_OK &&
              bq_read_temp(&temp) == ESP_OK;
    int before = b->active;
    uint16_t bleed = b->bleed_mask;
    bms_out_t o = bms_step(b, now, ok, mv, cur, temp);
    if (o.select_cell != before || o.select_cell < 0) board->select_cell(o.select_cell);
    /* If I2C is dead these writes fail; the BQ host watchdog then opens the FETs. */
    if (o.fets_off) bq_subcommand(0x0095);             /* ALL_FETS_OFF */
    if (o.bleed_mask != bleed || !ok) bq_set_bleed(o.bleed_mask);
    static uint8_t counter;
    for (int n = 0; n < 4; n++) {
        uint32_t id; uint8_t d[8];
        bms_can_frame(b, n, counter, &id, d);
        board->can_send(id, d);
    }
    counter++;
}
