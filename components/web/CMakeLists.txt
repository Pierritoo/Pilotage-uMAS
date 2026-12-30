idf_component_register(SRCS web.c web_server_esp.c
                       INCLUDE_DIRS include
                       REQUIRES cli
                       PRIV_REQUIRES motor_ctrl params hal_adc esp_wifi esp_http_server esp_event
                                     esp_netif nvs_flash esp_timer freertos
                       EMBED_TXTFILES index.html)
