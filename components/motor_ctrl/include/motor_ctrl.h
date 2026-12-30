/*
 * Rôle : orchestration. Valide les consignes, surveille les protections et le watchdog de
 *        consigne, puis passe des événements à la machine d'état.
 * Unités : Hz électriques, A, degrés mécaniques, ms.
 * Contexte : API appelable depuis plusieurs tâches (protégée par motor_port_lock), jamais en ISR.
 *            motor_ctrl_tick() est appelé toutes les MOTOR_CTRL_PERIOD_MS.
 */
#pragma once

#include "hal_adc.h"
#include "motor_sm.h"

#define MOTOR_CTRL_PERIOD_MS 1u

typedef struct {
    motor_state_t state;
    bool armed;
    bool outputs_active;
    float f_cmd_hz;
    uint32_t fault_mask;
    hal_adc_meas_t meas;
    float pos_cmd_deg; /* consigne de position */
    float pos_est_deg; /* angle intégré à partir de la commande, PAS une mesure */
} motor_status_t;

/* Appelée après safety_init(). Sorties coupées, état IDLE, désarmé. */
void motor_ctrl_init(void);
motor_result_t motor_ctrl_enable(uint32_t now_ms);
motor_result_t motor_ctrl_disable(void);
/* Coupure immédiate. */
motor_result_t motor_ctrl_stop(void);
motor_result_t motor_ctrl_align(float i_amp, uint32_t now_ms);
motor_result_t motor_ctrl_speed(float f_e_hz, uint32_t now_ms);
motor_result_t motor_ctrl_fault_clear(void);
/* Signe de vie de l'opérateur : relance le watchdog de consigne. */
void motor_ctrl_keepalive(uint32_t now_ms);
void motor_ctrl_zero(void);
void motor_ctrl_tick(uint32_t now_ms);
void motor_ctrl_get_status(motor_status_t *out);

/* Fournis par motor_port_esp.c sur cible, par les tests sur PC. */
void motor_port_lock(void);
void motor_port_unlock(void);
