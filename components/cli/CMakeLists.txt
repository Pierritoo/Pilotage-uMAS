idf_component_register(SRCS "cli_line.c" "cli_cmd.c" "cli_task_esp.c"
                       INCLUDE_DIRS "include"
                       PRIV_REQUIRES motor_ctrl params safety hal_adc hal_gpio sensor_pos
                                     esp_driver_uart esp_driver_usb_serial_jtag esp_timer freertos)
