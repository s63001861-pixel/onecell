#!/bin/sh
set -e
cd "$(dirname "$0")/.."
F="-Wall -Wextra -Werror -Ifirmware/main"
gcc $F tests/test_logic.c firmware/main/protection.c firmware/main/balance_logic.c -o /tmp/onecell_logic
/tmp/onecell_logic
gcc $F -Itests/mock tests/test_sil.c firmware/main/bq76952.c firmware/main/bq_config.c firmware/main/bms_app.c \
    firmware/main/bms_core.c firmware/main/protection.c firmware/main/balance_logic.c -o /tmp/onecell_sil
/tmp/onecell_sil
