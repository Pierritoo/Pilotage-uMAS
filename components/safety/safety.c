#include "safety.h"

#include "hal_gpio.h"
#include "hal_pwm.h"

#include <math.h>
#include <stdatomic.h>

static atomic_uint_fast32_t s_pending;
static atomic_uint_fast32_t s_heartbeat_ms;
static atomic_bool s_heartbeat_seen;

uint32_t safety_check(const hal_adc_meas_t *meas, const safety_limits_t *limits)
{
    if (!meas->valid || !isfinite(meas->i_a_amp) || !isfinite(meas->i_b_amp) ||
        !isfinite(meas->i_c_amp) || !isfinite(meas->vbus_v)) {
        return SAFETY_FAULT_MEASUREMENT;
    }
    uint32_t faults = 0;
    if (fabsf(meas->i_a_amp) > limits->i_max_amp || fabsf(meas->i_b_amp) > limits->i_max_amp ||
        fabsf(meas->i_c_amp) > limits->i_max_amp) {
        faults |= SAFETY_FAULT_OVERCURRENT;
    }
    if (meas->vbus_v < limits->vbus_min_v) {
        faults |= SAFETY_FAULT_VBUS_LOW;
    }
    if (meas->vbus_v > limits->vbus_max_v) {
        faults |= SAFETY_FAULT_VBUS_HIGH;
    }
    return faults;
}

static void on_input(hal_gpio_input_t input)
{
    safety_trip(input == HAL_GPIO_ESTOP ? SAFETY_FAULT_ESTOP : SAFETY_FAULT_DRIVER);
}

void safety_init(void)
{
    atomic_store(&s_pending, 0);
    atomic_store(&s_heartbeat_seen, false);
    hal_gpio_init(on_input);
    /* Une entrée déjà active au démarrage ne produit pas de front. */
    const uint32_t live = safety_live_inputs();
    if (live != 0) {
        safety_trip(live);
    }
}

void safety_trip(uint32_t cause)
{
    hal_pwm_emergency_off();
    atomic_fetch_or(&s_pending, cause);
}

uint32_t safety_take_pending(void)
{
    return (uint32_t)atomic_exchange(&s_pending, 0);
}

uint32_t safety_pending(void)
{
    return (uint32_t)atomic_load(&s_pending);
}

uint32_t safety_live_inputs(void)
{
    uint32_t faults = 0;
    if (hal_gpio_input_active(HAL_GPIO_DRIVER_FAULT)) {
        faults |= SAFETY_FAULT_DRIVER;
    }
    if (hal_gpio_input_active(HAL_GPIO_ESTOP)) {
        faults |= SAFETY_FAULT_ESTOP;
    }
    return faults;
}

void safety_heartbeat(uint32_t now_ms)
{
    atomic_store(&s_heartbeat_ms, now_ms);
    atomic_store(&s_heartbeat_seen, true);
}

void safety_watchdog_poll(uint32_t now_ms)
{
    if (!atomic_load(&s_heartbeat_seen)) {
        return;
    }
    /* Différence signée : un battement arrivé juste après la lecture de now_ms est toléré. */
    const int32_t age_ms = (int32_t)(now_ms - (uint32_t)atomic_load(&s_heartbeat_ms));
    if (age_ms > (int32_t)SAFETY_LOOP_TIMEOUT_MS) {
        safety_trip(SAFETY_FAULT_WATCHDOG);
    }
}
