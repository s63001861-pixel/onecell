/* BQ76952 configuration. Addresses: TRM SLUUBY2B data memory summary.
   Protection bit meanings follow the datasheet register tables. */
#include "bq76952.h"

const bq_setting_t bq_settings[] = {
    { 0x9304, 0x807F, 2 },  /* Vcell Mode: 8S, VC1-VC7 and VC16 */
    { 0x9261, 0x8C,   1 },  /* Protections A: SCD, COV, CUV */
    { 0x9263, 0x02,   1 },  /* Protections C: host watchdog */
    { 0x92B2, 5,      2 },  /* HWD delay, seconds */
    { 0x9275, 50,     1 },  /* CUV 50 x 50.6 mV = 2530 mV */
    { 0x9278, 72,     1 },  /* COV 72 x 50.6 mV = 3643 mV */
    { 0x9343, 0x0050, 2 },  /* Mfg Status Init: autonomous FET control */
};
const int bq_settings_count = sizeof bq_settings / sizeof bq_settings[0];
