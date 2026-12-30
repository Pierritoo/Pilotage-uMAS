#include "motor_sm.h"

#include "safety.h"

#include <stddef.h>

void motor_sm_init(motor_sm_t *sm, const motor_sm_ops_t *ops)
{
    *sm = (motor_sm_t){.ops = ops, .state = MOTOR_STATE_INIT};
    ops->outputs_disable();
}

/* Entrée dans un état sans puissance. */
static void enter_off(motor_sm_t *sm, motor_state_t state)
{
    sm->ops->outputs_disable();
    sm->state = state;
    sm->run_pending = false;
    sm->f_cmd_hz = 0.0f;
    sm->i_align_amp = 0.0f;
}

static void enter_fault(motor_sm_t *sm, uint32_t mask)
{
    enter_off(sm, MOTOR_STATE_FAULT);
    sm->armed = false;
    sm->fault_mask |= mask;
}

static motor_result_t start_align(motor_sm_t *sm, float i_align_amp, uint32_t now_ms)
{
    if (!sm->ops->outputs_enable()) {
        enter_fault(sm, SAFETY_FAULT_OUTPUTS);
        return MOTOR_ERR_FAULT;
    }
    sm->state = MOTOR_STATE_ALIGN;
    sm->i_align_amp = i_align_amp;
    sm->align_start_ms = now_ms;
    return MOTOR_OK;
}

motor_result_t motor_sm_dispatch(motor_sm_t *sm, const motor_event_t *ev)
{
    /* Événements acceptés dans tous les états. */
    switch (ev->type) {
    case MOTOR_EV_FAULT:
        enter_fault(sm, ev->fault_mask);
        return MOTOR_OK;
    case MOTOR_EV_STOP:
    case MOTOR_EV_DISABLE:
        sm->armed = false;
        enter_off(sm, sm->state == MOTOR_STATE_FAULT ? MOTOR_STATE_FAULT : MOTOR_STATE_IDLE);
        return MOTOR_OK;
    default:
        break;
    }

    switch (sm->state) {
    case MOTOR_STATE_INIT:
        if (ev->type == MOTOR_EV_INIT_DONE) {
            enter_off(sm, MOTOR_STATE_IDLE);
            return MOTOR_OK;
        }
        return MOTOR_ERR_STATE;

    case MOTOR_STATE_IDLE:
        if (ev->type == MOTOR_EV_ENABLE) {
            sm->armed = true;
            return MOTOR_OK;
        }
        if (ev->type == MOTOR_EV_ALIGN || ev->type == MOTOR_EV_SPEED) {
            if (!sm->armed) {
                return MOTOR_ERR_NOT_ARMED;
            }
            if (ev->type == MOTOR_EV_ALIGN) {
                return start_align(sm, ev->value, ev->now_ms);
            }
            if (ev->value == 0.0f) {
                return MOTOR_ERR_RANGE;
            }
            const motor_result_t r = start_align(sm, ev->i_align_amp, ev->now_ms);
            if (r == MOTOR_OK) {
                sm->run_pending = true;
                sm->f_cmd_hz = ev->value;
            }
            return r;
        }
        return MOTOR_ERR_STATE;

    case MOTOR_STATE_ALIGN:
        if (ev->type == MOTOR_EV_SPEED) {
            sm->run_pending = true;
            sm->f_cmd_hz = ev->value;
            return MOTOR_OK;
        }
        if (ev->type == MOTOR_EV_ALIGN_DONE) {
            if (sm->run_pending) {
                sm->state = MOTOR_STATE_RUN;
                sm->run_pending = false;
            } else {
                /* Pas de courant continu maintenu indéfiniment : retour au repos. */
                enter_off(sm, MOTOR_STATE_IDLE);
            }
            return MOTOR_OK;
        }
        break;

    case MOTOR_STATE_RUN:
        if (ev->type == MOTOR_EV_SPEED) {
            sm->f_cmd_hz = ev->value;
            return MOTOR_OK;
        }
        break;

    case MOTOR_STATE_FAULT:
        if (ev->type == MOTOR_EV_FAULT_CLEAR) {
            sm->fault_mask = 0;
            enter_off(sm, MOTOR_STATE_IDLE);
            return MOTOR_OK;
        }
        return MOTOR_ERR_FAULT;
    }

    /* ALIGN et RUN. */
    if (ev->type == MOTOR_EV_CMD_TIMEOUT) {
        sm->armed = false;
        enter_off(sm, MOTOR_STATE_IDLE);
        return MOTOR_OK;
    }
    return MOTOR_ERR_STATE;
}

const char *motor_state_name(motor_state_t state)
{
    static const char *const names[] = {"INIT", "IDLE", "ALIGN", "RUN", "FAULT"};
    return (size_t)state < sizeof(names) / sizeof(names[0]) ? names[state] : "?";
}
