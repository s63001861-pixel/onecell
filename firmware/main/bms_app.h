#pragma once
#include "bms_core.h"
typedef struct {                       /* board outputs, real GPIO or simulated */
    void (*select_cell)(int cell);     /* -1 = off; must break before make */
    void (*can_send)(uint32_t id, const uint8_t d[8]);
} bms_board_t;
void bms_app_step(bms_t *b, const bms_board_t *board, int64_t now_ms);
