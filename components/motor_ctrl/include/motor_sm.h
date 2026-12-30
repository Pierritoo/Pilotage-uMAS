/*
 * Rôle : machine d'état moteur. motor_sm_dispatch() est la SEULE fonction qui change d'état
 *        et qui active les sorties.
 *        (Exception voulue : safety_trip() les coupe directement, y compris en ISR.)
 * Unités : Hz électriques, A, ms.
 * Contexte : tâches, sous le verrou de motor_ctrl. Fonction sans dépendance ESP-IDF.
 * Invariants : sorties actives seulement en ALIGN et RUN ; FAULT désarme ; on ne quitte
 *              FAULT que par MOTOR_EV_FAULT_CLEAR.
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    MOTOR_STATE_INIT,
    MOTOR_STATE_IDLE,
    MOTOR_STATE_ALIGN,
    MOTOR_STATE_RUN,
    MOTOR_STATE_FAULT
} motor_state_t;

typedef enum {
    MOTOR_EV_INIT_DONE,
    MOTOR_EV_ENABLE,
    MOTOR_EV_DISABLE,
    MOTOR_EV_STOP,
    MOTOR_EV_ALIGN,
    MOTOR_EV_SPEED,
    MOTOR_EV_ALIGN_DONE,
    MOTOR_EV_CMD_TIMEOUT,
    MOTOR_EV_FAULT,
    MOTOR_EV_FAULT_CLEAR
} motor_event_type_t;

typedef struct {
    motor_event_type_t type;
    float value;         /* ALIGN : courant en A ; SPEED : fréquence électrique en Hz */
    float i_align_amp;   /* SPEED depuis IDLE : courant de l'alignement préalable, en A */
    uint32_t fault_mask; /* FAULT : causes SAFETY_FAULT_* */
    uint32_t now_ms;
} motor_event_t;

typedef enum {
    MOTOR_OK,
    MOTOR_ERR_STATE,     /* commande interdite dans cet état */
    MOTOR_ERR_NOT_ARMED, /* `enable` requis */
    MOTOR_ERR_FAULT,     /* défaut présent */
    MOTOR_ERR_RANGE,     /* consigne hors bornes */
    MOTOR_ERR_CONFIG     /* paramètres incohérents ou matériel interdit */
} motor_result_t;

typedef struct {
    bool (*outputs_enable)(void); /* false si les sorties sont verrouillées */
    void (*outputs_disable)(void);
} motor_sm_ops_t;

typedef struct {
    const motor_sm_ops_t *ops;
    motor_state_t state;
    bool armed;
    bool run_pending; /* passer en RUN à la fin de l'alignement */
    float f_cmd_hz;
    float i_align_amp;
    uint32_t align_start_ms;
    uint32_t fault_mask;
} motor_sm_t;

void motor_sm_init(motor_sm_t *sm, const motor_sm_ops_t *ops);
motor_result_t motor_sm_dispatch(motor_sm_t *sm, const motor_event_t *ev);
const char *motor_state_name(motor_state_t state);
