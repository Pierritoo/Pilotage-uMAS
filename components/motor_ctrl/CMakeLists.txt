idf_component_register(SRCS "motor_sm.c" "motor_ctrl.c" "motor_port_esp.c"
                       INCLUDE_DIRS "include"
                       REQUIRES hal_adc
                       PRIV_REQUIRES hal_pwm params safety freertos)
