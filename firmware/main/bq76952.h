#pragma once
#include <stdint.h>
#include "esp_err.h"
esp_err_t bq_init(void);
esp_err_t bq_read_cells(int16_t *mv);          /* NCELLS values, mV */
esp_err_t bq_read_current(int16_t *raw);       /* CC2; + means charging */
esp_err_t bq_read_temp(int16_t *deci_c);       /* TS1 */
esp_err_t bq_subcommand(uint16_t cmd);

typedef struct { uint16_t addr, value; uint8_t len; } bq_setting_t;
extern const bq_setting_t bq_settings[];
extern const int bq_settings_count;
esp_err_t bq_configure(void);                  /* write all settings, read each back */
esp_err_t bq_set_bleed(uint16_t mask);         /* passive balancing */
