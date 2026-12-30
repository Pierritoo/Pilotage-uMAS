#pragma once

#include "hal_adc.h"
#include "hal_gpio.h"
#include "hal_pwm.h"
#include "motor_ctrl.h"
#include "params.h"
#include "safety.h"
#include "unity.h"

/* Système neuf, comme après un reset. */
static inline void system_reset(void)
{
    params_reset_defaults();
    hal_adc_sim_set(0.0f, 0.0f, HAL_ADC_SIM_VBUS_V);
    hal_gpio_sim_set(HAL_GPIO_DRIVER_FAULT, false);
    hal_gpio_sim_set(HAL_GPIO_ESTOP, false);
    hal_pwm_disable();
    hal_pwm_clear_latch();
    safety_init();
    motor_ctrl_init();
}

static inline motor_status_t status(void)
{
    motor_status_t s;
    motor_ctrl_get_status(&s);
    return s;
}
