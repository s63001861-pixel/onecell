#pragma once
/* Hardware-independent BMS logic. Built for the ESP32 and for the PC simulation. */
#include <stdbool.h>
#include <stdint.h>
#include "config.h"

typedef enum { BMS_REST, BMS_BALANCE, BMS_FAULT, BMS_COMM_LOST } bms_state_t;

typedef struct {
    bms_state_t state;
    uint32_t faults;           /* latched until reset */
    int active;                /* cell on the shared charger, -1 = none */
    uint16_t bleed_mask;       /* passive balancing, bit = VC input - 1 */
    int64_t changed_ms, last_ms;
    int32_t soc_x10[NCELLS];   /* 0.1 % */
    int64_t charge_mams;       /* coulomb counter remainder, mA*ms */
    int comm_errors;
    bool soc_valid;
    int16_t mv[NCELLS], temp_dc, current_ma;
} bms_t;

typedef struct {               /* what the outputs must be after one step */
    int select_cell;           /* -1 = charger and decoder off */
    bool fets_off;
    uint16_t bleed_mask;
} bms_out_t;

void bms_init(bms_t *b);
bms_out_t bms_step(bms_t *b, int64_t now_ms, bool comm_ok, const int16_t *mv,
                   int16_t current_ma, int16_t temp_dc);
int bms_soc_from_ocv(int mv);                    /* 0.1 % , LFP rest voltage */
int bms_weakest(const bms_t *b);                 /* index of lowest SOC */
/* CAN frames 0x100..0x103, see docs/can_interface.md */
void bms_can_frame(const bms_t *b, int n, uint8_t counter, uint32_t *id, uint8_t d[8]);
