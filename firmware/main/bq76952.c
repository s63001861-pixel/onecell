/* I2C without CRC (base BQ76952 part). CRC variants need extra bytes. */
#include "bq76952.h"
#include "config.h"
#include "driver/i2c_master.h"
#include "esp_rom_sys.h"

#define BQ_ADDR 0x08
static i2c_master_dev_handle_t dev;

/* 8S wiring: cells 1-7 on VC0..VC7, cell 8 on VC15..VC16 */
static const uint8_t channel[NCELLS] = {1, 2, 3, 4, 5, 6, 7, 16};

static esp_err_t rd16(uint8_t cmd, int16_t *out)
{
    uint8_t b[2];
    esp_err_t e = i2c_master_transmit_receive(dev, &cmd, 1, b, 2, 100);
    if (e == ESP_OK) *out = (int16_t)(b[0] | (b[1] << 8));
    return e;
}

esp_err_t bq_init(void)
{
    i2c_master_bus_config_t bus = {
        .i2c_port = -1, .sda_io_num = PIN_SDA, .scl_io_num = PIN_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = false,   /* use external resistors */
    };
    i2c_device_config_t cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = BQ_ADDR,
        .scl_speed_hz = 100000,
    };
    i2c_master_bus_handle_t h;
    esp_err_t e = i2c_new_master_bus(&bus, &h);
    if (e != ESP_OK) return e;
    return i2c_master_bus_add_device(h, &cfg, &dev);
}

esp_err_t bq_read_cells(int16_t *mv)
{
    for (int i = 0; i < NCELLS; i++) {
        esp_err_t e = rd16(0x14 + 2 * (channel[i] - 1), &mv[i]);
        if (e != ESP_OK) return e;
    }
    return ESP_OK;
}

esp_err_t bq_read_current(int16_t *raw) { return rd16(0x3A, raw); }

esp_err_t bq_read_temp(int16_t *deci_c)
{
    int16_t k;
    esp_err_t e = rd16(0x70, &k);                /* 0.1 K */
    if (e == ESP_OK) *deci_c = k - 2731;
    return e;
}

esp_err_t bq_subcommand(uint16_t cmd)
{
    uint8_t b[3] = {0x3E, cmd & 0xFF, cmd >> 8};
    return i2c_master_transmit(dev, b, sizeof b, 100);
}

static esp_err_t write_mem(uint16_t addr, uint16_t v, int len)
{
    uint8_t w[5] = {0x3E, addr & 0xFF, addr >> 8, v & 0xFF, v >> 8};
    esp_err_t e = i2c_master_transmit(dev, w, 3 + len, 100);
    if (e != ESP_OK) return e;
    uint8_t sum = 0;
    for (int i = 1; i < 3 + len; i++) sum += w[i];
    uint8_t c[3] = {0x60, (uint8_t)~sum, (uint8_t)(len + 4)};   /* checksum, length */
    return i2c_master_transmit(dev, c, 3, 100);
}

esp_err_t bq_configure(void)
{
    esp_err_t e = bq_subcommand(0x0090);       /* SET_CFGUPDATE */
    esp_rom_delay_us(2000);
    for (int i = 0; e == ESP_OK && i < bq_settings_count; i++) {
        const bq_setting_t *s = &bq_settings[i];
        e = write_mem(s->addr, s->value, s->len);
        if (e != ESP_OK) break;
        e = bq_subcommand(s->addr);            /* select address again, read back */
        esp_rom_delay_us(2000);
        uint8_t reg = 0x40, r[2] = {0, 0};
        if (e == ESP_OK) e = i2c_master_transmit_receive(dev, &reg, 1, r, s->len, 100);
        if (e == ESP_OK && (r[0] | (r[1] << 8)) != s->value) e = ESP_FAIL;
    }
    esp_err_t x = bq_subcommand(0x0092);       /* EXIT_CFGUPDATE */
    return e != ESP_OK ? e : x;
}

esp_err_t bq_set_bleed(uint16_t mask) { return write_mem(0x0083, mask, 2); }  /* CB_ACTIVE_CELLS */
