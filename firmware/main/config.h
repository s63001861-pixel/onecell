#pragma once
/* LFP cell limits and balancing settings. */
#define NCELLS 8
#define CELL_UV_MV 2500
#define CELL_OV_MV 3650
#define TEMP_MAX_DC 550        /* 0.1 degC */
#define TEMP_CHG_MIN_DC 0
#define BAL_START_DELTA_MV 15
#define BAL_TOP_MV 3400        /* balance only near top of charge (LFP) */
#define BAL_TARGET_MAX_MV 3550
#define BAL_ON_MS 20000
#define BAL_REST_MS 2000
#define CELL_CAPACITY_MAH 2500   /* cell capacity */
#define SOC_FULL_MV 3550
#define CHG_DETECT_MA 50
#define TEMP_PLAUSIBLE_MIN_DC -400
#define TEMP_PLAUSIBLE_MAX_DC 1200
/* Pins: chip-level ESP32-S3FN8 board rev C (GPIO33-42 face the BMS header).
   GPIO39-42 are the JTAG pins; debugging uses the built-in USB-JTAG instead. */
#define PIN_BQ_ALERT 39
#define PIN_STATUS_LED 21
#define PIN_SDA 37
#define PIN_SCL 38
#define PIN_DEC_A 33
#define PIN_DEC_B 34
#define PIN_DEC_C 35
#define PIN_DEC_EN 36           /* needs external pull-down */
#define PIN_CHG_EN 40          /* needs external pull-down */
#define PIN_CAN_TX 41
#define PIN_CAN_RX 42
