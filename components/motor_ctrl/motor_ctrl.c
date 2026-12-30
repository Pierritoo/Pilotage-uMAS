#include "motor_ctrl.h"

#include "hal_pwm.h"
#include "params.h"
#include "safety.h"

#include <math.h>

#define MS_PER_S 1000.0f

static const motor_sm_ops_t s_ops = {
    .outputs_enable = hal_pwm_enable,
    .outputs_disable = hal_pwm_disable,
};

static motor_sm_t s_sm;
static uint32_t s_last_cmd_ms;
static float s_pos_cmd_deg;
static float s_pos_est_deg;

static safety_limits_t limits_now(void)
{
    return (safety_limits_t){
        .i_max_amp = params_get(PARAM_SAFETY_I_MAX_A),
        .vbus_min_v = params_get(PARAM_SAFETY_VBUS_MIN_V),
        .vbus_max_v = params_get(PARAM_SAFETY_VBUS_MAX_V),
    };
}

static motor_result_t dispatch(motor_event_t ev)
{
    return motor_sm_dispatch(&s_sm, &ev);
}

/* Transmet à la machine d'état les défauts mémorisés par safety et ceux des mesures. */
static void poll_faults(void)
{
    const hal_adc_meas_t meas = hal_adc_read();
    const safety_limits_t limits = limits_now();
    uint32_t faults = safety_check(&meas, &limits);
    /* Au repos désarmé, une tension bus absente n'est pas un événement : `enable` la vérifie. */
    if (s_sm.state == MOTOR_STATE_IDLE && !s_sm.armed) {
        faults &= ~(SAFETY_FAULT_VBUS_LOW);
    }
    if (faults != 0) {
        safety_trip(faults);
    }
    const uint32_t pending = safety_take_pending();
    if (pending != 0) {
        dispatch((motor_event_t){.type = MOTOR_EV_FAULT, .fault_mask = pending});
    }
}

void motor_ctrl_init(void)
{
    motor_port_lock();
    motor_sm_init(&s_sm, &s_ops);
    s_last_cmd_ms = 0;
    s_pos_cmd_deg = 0.0f;
    s_pos_est_deg = 0.0f;
    dispatch((motor_event_t){.type = MOTOR_EV_INIT_DONE});
    poll_faults();
    motor_port_unlock();
}

motor_result_t motor_ctrl_enable(uint32_t now_ms)
{
    motor_port_lock();
    motor_result_t r;
    poll_faults();
    const hal_adc_meas_t meas = hal_adc_read();
    const safety_limits_t limits = limits_now();
    if (s_sm.state == MOTOR_STATE_FAULT) {
        r = MOTOR_ERR_FAULT;
    } else if (params_check_consistency() != NULL ||
               (hal_pwm_has_power() && hal_adc_is_simulated())) {
        r = MOTOR_ERR_CONFIG;
    } else if (safety_check(&meas, &limits) != 0) {
        r = MOTOR_ERR_FAULT;
    } else {
        s_last_cmd_ms = now_ms;
        r = dispatch((motor_event_t){.type = MOTOR_EV_ENABLE});
    }
    motor_port_unlock();
    return r;
}

motor_result_t motor_ctrl_disable(void)
{
    motor_port_lock();
    const motor_result_t r = dispatch((motor_event_t){.type = MOTOR_EV_DISABLE});
    motor_port_unlock();
    return r;
}

motor_result_t motor_ctrl_stop(void)
{
    motor_port_lock();
    const motor_result_t r = dispatch((motor_event_t){.type = MOTOR_EV_STOP});
    motor_port_unlock();
    return r;
}

motor_result_t motor_ctrl_align(float i_amp, uint32_t now_ms)
{
    motor_port_lock();
    motor_result_t r;
    poll_faults();
    if (!isfinite(i_amp) || i_amp <= 0.0f || i_amp > params_get(PARAM_ALIGN_I_MAX_A)) {
        r = MOTOR_ERR_RANGE;
    } else {
        r = dispatch((motor_event_t){.type = MOTOR_EV_ALIGN, .value = i_amp, .now_ms = now_ms});
        if (r == MOTOR_OK) {
            s_last_cmd_ms = now_ms;
        }
    }
    motor_port_unlock();
    return r;
}

motor_result_t motor_ctrl_speed(float f_e_hz, uint32_t now_ms)
{
    motor_port_lock();
    motor_result_t r;
    poll_faults();
    /* align.i_a est modifiable à chaud : revérifié avant d'être utilisé. */
    if (!isfinite(f_e_hz) || fabsf(f_e_hz) > params_get(PARAM_OL_F_MAX_HZ) ||
        params_get(PARAM_ALIGN_I_A) > params_get(PARAM_ALIGN_I_MAX_A)) {
        r = MOTOR_ERR_RANGE;
    } else {
        r = dispatch((motor_event_t){.type = MOTOR_EV_SPEED,
                                     .value = f_e_hz,
                                     .i_align_amp = params_get(PARAM_ALIGN_I_A),
                                     .now_ms = now_ms});
        if (r == MOTOR_OK) {
            s_last_cmd_ms = now_ms;
        }
    }
    motor_port_unlock();
    return r;
}

motor_result_t motor_ctrl_fault_clear(void)
{
    motor_port_lock();
    motor_result_t r = MOTOR_ERR_STATE;
    if (s_sm.state == MOTOR_STATE_FAULT) {
        (void)safety_take_pending();
        const hal_adc_meas_t meas = hal_adc_read();
        const safety_limits_t limits = limits_now();
        const uint32_t live = safety_check(&meas, &limits) | safety_live_inputs();
        if (live != 0) {
            dispatch((motor_event_t){.type = MOTOR_EV_FAULT, .fault_mask = live});
            r = MOTOR_ERR_FAULT;
        } else {
            hal_pwm_clear_latch();
            /* Un déclenchement survenu entre-temps doit rester verrouillé. */
            if (safety_pending() != 0) {
                hal_pwm_emergency_off();
                poll_faults();
                r = MOTOR_ERR_FAULT;
            } else {
                r = dispatch((motor_event_t){.type = MOTOR_EV_FAULT_CLEAR});
            }
        }
    }
    motor_port_unlock();
    return r;
}

void motor_ctrl_keepalive(uint32_t now_ms)
{
    motor_port_lock();
    s_last_cmd_ms = now_ms;
    motor_port_unlock();
}

void motor_ctrl_zero(void)
{
    motor_port_lock();
    s_pos_cmd_deg = 0.0f;
    s_pos_est_deg = 0.0f;
    motor_port_unlock();
}

void motor_ctrl_tick(uint32_t now_ms)
{
    motor_port_lock();
    safety_heartbeat(now_ms);
    poll_faults();
    if (s_sm.state == MOTOR_STATE_ALIGN || s_sm.state == MOTOR_STATE_RUN) {
        const float silence_ms = (float)(int32_t)(now_ms - s_last_cmd_ms);
        const float align_ms = (float)(int32_t)(now_ms - s_sm.align_start_ms);
        if (silence_ms > params_get(PARAM_SAFETY_CMD_TIMEOUT_S) * MS_PER_S) {
            dispatch((motor_event_t){.type = MOTOR_EV_CMD_TIMEOUT});
        } else if (s_sm.state == MOTOR_STATE_ALIGN &&
                   align_ms >= params_get(PARAM_ALIGN_TIME_S) * MS_PER_S) {
            dispatch((motor_event_t){.type = MOTOR_EV_ALIGN_DONE});
        }
    }
    motor_port_unlock();
}

void motor_ctrl_get_status(motor_status_t *out)
{
    motor_port_lock();
    *out = (motor_status_t){
        .state = s_sm.state,
        .armed = s_sm.armed,
        .outputs_active = hal_pwm_outputs_active(),
        .f_cmd_hz = s_sm.f_cmd_hz,
        .fault_mask = s_sm.fault_mask,
        .meas = hal_adc_read(),
        .pos_cmd_deg = s_pos_cmd_deg,
        .pos_est_deg = s_pos_est_deg,
    };
    motor_port_unlock();
}
