#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/twai.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "config.h"
#include "bq76952.h"
#include "bms_app.h"
#include "esp_task_wdt.h"

static void out_init(int pin)
{
    gpio_reset_pin(pin);
    gpio_set_level(pin, 0);
    gpio_set_direction(pin, GPIO_MODE_OUTPUT);
}

static void balancer_off(void)
{
    gpio_set_level(PIN_CHG_EN, 0);
    gpio_set_level(PIN_DEC_EN, 0);
}

/* Break before make: off, wait, change address, connect, then charge */
static void balancer_select(int cell)
{
    balancer_off();
    if (cell < 0) return;
    vTaskDelay(pdMS_TO_TICKS(20));
    gpio_set_level(PIN_DEC_A, cell & 1);
    gpio_set_level(PIN_DEC_B, (cell >> 1) & 1);
    gpio_set_level(PIN_DEC_C, (cell >> 2) & 1);
    esp_rom_delay_us(10);
    gpio_set_level(PIN_DEC_EN, 1);
    vTaskDelay(pdMS_TO_TICKS(20));
    gpio_set_level(PIN_CHG_EN, 1);
}

static void can_init(void)
{
    twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT(PIN_CAN_TX, PIN_CAN_RX, TWAI_MODE_NORMAL);
    twai_timing_config_t t = TWAI_TIMING_CONFIG_500KBITS();
    twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();
    if (twai_driver_install(&g, &t, &f) == ESP_OK) twai_start();
}

static void can_send(uint32_t id, const uint8_t d[8])
{
    twai_message_t m = {.identifier = id, .data_length_code = 8};
    for (int i = 0; i < 8; i++) m.data[i] = d[i];
    twai_transmit(&m, pdMS_TO_TICKS(10));
}

void app_main(void)
{
    const int outs[] = {PIN_DEC_A, PIN_DEC_B, PIN_DEC_C, PIN_DEC_EN, PIN_CHG_EN};
    for (int i = 0; i < 5; i++) out_init(outs[i]);
    ESP_ERROR_CHECK(bq_init());
    ESP_ERROR_CHECK(bq_configure());
    ESP_ERROR_CHECK(bq_subcommand(0x0095));      /* stay off until cells are checked */
    bool enabled = false;
    can_init();
    ESP_ERROR_CHECK(esp_task_wdt_add(NULL));     /* hang -> panic -> reset */

    const bms_board_t board = {balancer_select, can_send};
    static bms_t bms;
    bms_init(&bms);
    printf("ms,c1,c2,c3,c4,c5,c6,c7,c8,current_mA,temp_dC,faults,bal,state,soc_min_x10\n");
    while (1) {
        int64_t now = esp_timer_get_time() / 1000;
        bms_app_step(&bms, &board, now);
        if (!enabled && !bms.faults && bms.state != BMS_COMM_LOST)
            enabled = bq_subcommand(0x0096) == ESP_OK;   /* ALL_FETS_ON, once */
        printf("%lld", (long long)now);
        for (int i = 0; i < NCELLS; i++) printf(",%d", bms.mv[i]);
        printf(",%d,%d,%lu,%d,%d,%ld\n", bms.current_ma, bms.temp_dc, (unsigned long)bms.faults,
               bms.active + 1, bms.state, (long)bms.soc_x10[bms_weakest(&bms)]);
        ESP_ERROR_CHECK(esp_task_wdt_reset());
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
