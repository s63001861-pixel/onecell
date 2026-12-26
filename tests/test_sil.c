/* Software-in-the-loop: the real driver and BMS logic run against a BQ76952 and pack model on the PC. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "bms_app.h"
#include "bq76952.h"
#include "protection.h"
#include "driver/i2c_master.h"

static struct {
    int mv[NCELLS], cur_ma, temp_dc;
    bool i2c_dead, fets_on;
    int64_t now, last_comm;
    uint8_t mem[65536], sel[2];
    int selected, max_selected_changes;
    uint8_t can[4][8];
    uint16_t bleed;
} m;

static void reset_model(void)
{
    memset(&m, 0, sizeof m);
    for (int i = 0; i < NCELLS; i++) m.mv[i] = 3300;
    m.temp_dc = 250; m.selected = -1;
}
static void chip_tick(void)   /* host watchdog inside the monitor */
{
    int delay = m.mem[0x92B2] | (m.mem[0x92B3] << 8);
    if ((m.mem[0x9263] & 0x02) && m.now - m.last_comm >= delay * 1000LL) m.fets_on = false;
}
esp_err_t i2c_new_master_bus(const i2c_master_bus_config_t *c, i2c_master_bus_handle_t *h) { (void)c; *h = &m; return ESP_OK; }
esp_err_t i2c_master_bus_add_device(i2c_master_bus_handle_t h, const i2c_device_config_t *c, i2c_master_dev_handle_t *d) { (void)c; *d = h; return ESP_OK; }

esp_err_t i2c_master_transmit(i2c_master_dev_handle_t d, const uint8_t *b, size_t n, int t)
{
    (void)d; (void)t;
    if (m.i2c_dead) return ESP_FAIL;
    m.last_comm = m.now;
    static uint8_t data[2]; static int dlen;
    if (b[0] == 0x3E) {
        m.sel[0] = b[1]; m.sel[1] = b[2];
        dlen = (int)n - 3;
        if (dlen) memcpy(data, b + 3, dlen);
        int a = b[1] | (b[2] << 8);
        if (!dlen && a == 0x0095) m.fets_on = false;
        if (!dlen && a == 0x0096) m.fets_on = true;
    } else if (b[0] == 0x60) {
        uint8_t sum = m.sel[0] + m.sel[1];
        for (int i = 0; i < dlen; i++) sum += data[i];
        if ((uint8_t)~sum != b[1] || b[2] != dlen + 4) return ESP_FAIL;
        int a = m.sel[0] | (m.sel[1] << 8);
        if (a == 0x0083) m.bleed = data[0] | (data[1] << 8);
        else memcpy(&m.mem[a], data, dlen);
    }
    return ESP_OK;
}
esp_err_t i2c_master_transmit_receive(i2c_master_dev_handle_t d, const uint8_t *w, size_t wn, uint8_t *r, size_t rn, int t)
{
    (void)d; (void)wn; (void)t;
    if (m.i2c_dead) return ESP_FAIL;
    m.last_comm = m.now;
    int reg = w[0], v = 0;
    if (reg == 0x40) { memcpy(r, &m.mem[m.sel[0] | (m.sel[1] << 8)], rn); return ESP_OK; }
    if (reg >= 0x14 && reg <= 0x32) {
        int vc = (reg - 0x14) / 2 + 1;
        v = vc <= 7 ? m.mv[vc - 1] : vc == 16 ? m.mv[7] : 0;
    } else if (reg == 0x3A) v = m.cur_ma;
    else if (reg == 0x70) v = m.temp_dc + 2731;
    r[0] = v & 0xFF; r[1] = (v >> 8) & 0xFF;
    return ESP_OK;
}

static void sel(int c) { m.selected = c; }
static void can(uint32_t id, const uint8_t d[8]) { memcpy(m.can[id - 0x100], d, 8); }
static const bms_board_t board = {sel, can};
static bms_t b;

static void run(int seconds)
{
    for (int i = 0; i < seconds * 2; i++) {
        m.now += 500; chip_tick(); bms_app_step(&b, &board, m.now);
        assert(!(m.selected >= 0 && m.bleed));      /* never both balancers */
    }
}
static void start(void)
{
    reset_model(); bms_init(&b);
    assert(bq_init() == ESP_OK && bq_configure() == ESP_OK && bq_subcommand(0x0096) == ESP_OK);
}
#define TEST(name) printf("PASS %s\n", name)

int main(void)
{
    start();
    assert((m.mem[0x9304] | (m.mem[0x9305] << 8)) == 0x807F);
    run(5); assert(m.fets_on && !b.faults && m.selected == -1); TEST("healthy pack stays on");

    start(); for (int i = 0; i < 8; i++) m.mv[i] = 3450; m.mv[7] = 3410;
    run(5); assert(m.selected == 7); TEST("weakest cell 8 gets the charger (VC16 mapping)");
    run(18); assert(m.selected == -1); TEST("charger stops after on-time");

    start(); for (int i = 0; i < 8; i++) m.mv[i] = 3560; m.mv[7] = 3580;
    run(3); assert(m.selected == -1 && m.bleed == 0x8000); TEST("passive bleed on cell 8 uses bit 15");

    start(); m.mv[2] = 3700; run(1); assert((b.faults & F_OV) && !m.fets_on); TEST("over-voltage opens FETs");
    m.mv[2] = 3300; run(5); assert(!m.fets_on && b.state == BMS_FAULT); TEST("fault stays latched");
    start(); m.mv[0] = 2400; run(1); assert((b.faults & F_UV) && !m.fets_on); TEST("under-voltage");
    start(); m.mv[4] = 0; run(1); assert((b.faults & F_SENSOR) && !m.fets_on); TEST("broken sense wire reading 0 V");
    start(); m.temp_dc = 700; run(1); assert((b.faults & F_HOT) && !m.fets_on); TEST("over-temperature");
    start(); m.temp_dc = -2000; run(1); assert((b.faults & F_SENSOR) && !m.fets_on); TEST("implausible NTC while idle");
    start(); m.temp_dc = -50; m.cur_ma = 1000; run(1); assert(b.faults & F_COLD_CHG); TEST("cold charging");

    start(); for (int i = 0; i < 8; i++) m.mv[i] = 3450; m.mv[1] = 3400; run(5);
    assert(m.selected == 1);
    m.i2c_dead = true; run(1); assert(m.selected == -1); TEST("I2C loss: balancer off at once");
    assert(m.fets_on); run(6); assert(!m.fets_on); TEST("I2C loss: monitor watchdog opens FETs after 5 s");
    m.i2c_dead = false; run(3); assert(!m.fets_on); TEST("FETs stay off after I2C returns");

    start(); run(2); m.now += 6000; chip_tick(); assert(!m.fets_on); TEST("firmware hang: watchdog opens FETs");

    start(); run(1); int s0 = b.soc_x10[0]; m.cur_ma = -2500; run(360);
    assert(s0 - b.soc_x10[0] >= 98 && s0 - b.soc_x10[0] <= 102); TEST("coulomb count: 0.1C-h removes about 10 % SOC");
    assert(m.can[2][0] == (uint8_t)(-2500 & 0xFF) && m.can[3][0] >= 1); TEST("CAN frames carry current and weakest cell");
    return 0;
}
