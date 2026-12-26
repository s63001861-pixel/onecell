/* Run on a PC:  gcc -Ifirmware/main tests/test_logic.c firmware/main/protection.c \
                 firmware/main/balance_logic.c -o t && ./t */
#include <assert.h>
#include <stdio.h>
#include "protection.h"
#include "balance_logic.h"
int main(void)
{
    int16_t ok[8] = {3450,3450,3420,3450,3450,3450,3450,3450};
    assert(protection_check(ok, 8, 250, 0) == 0);
    assert(balance_pick(ok, 8, 0) == 2);
    assert(balance_pick(ok, 8, F_OV) == -1);
    int16_t mid[8] = {3300,3300,3270,3300,3300,3300,3300,3300};
    assert(balance_pick(mid, 8, 0) == -1);
    ok[0] = 3700; assert(protection_check(ok, 8, 250, 0) & F_OV);
    ok[0] = 2400; assert(protection_check(ok, 8, 250, 0) & F_UV);
    ok[0] = 0;    assert(protection_check(ok, 8, 250, 0) & F_SENSOR);
    ok[0] = 3450; assert(protection_check(ok, 8, 600, 0) & F_HOT);
    assert(protection_check(ok, 8, -50, 1) & F_COLD_CHG);
    assert(protection_check(ok, 8, -50, 0) == 0);
    puts("all logic tests passed");
    return 0;
}
