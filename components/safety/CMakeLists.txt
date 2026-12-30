idf_component_register(SRCS "safety.c"
                       INCLUDE_DIRS "include"
                       REQUIRES hal_adc
                       PRIV_REQUIRES hal_gpio hal_pwm)
