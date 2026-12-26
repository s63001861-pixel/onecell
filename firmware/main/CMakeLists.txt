idf_component_register(SRCS "main.c" "bq76952.c" "bq_config.c" "bms_app.c" "bms_core.c"
                            "protection.c" "balance_logic.c"
                       INCLUDE_DIRS "." REQUIRES driver esp_timer esp_system)
