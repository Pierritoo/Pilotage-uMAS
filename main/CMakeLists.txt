idf_component_register(SRCS "app_main.c"
                       PRIV_REQUIRES motor_ctrl safety params cli nvs_flash esp_timer
                                     esp_system freertos)
