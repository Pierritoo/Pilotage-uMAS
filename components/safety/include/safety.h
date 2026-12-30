/*
 * Rôle : surintensité, tension bus, défaut driver, arrêt d'urgence, watchdog de la boucle.
 * Unités : A, V, ms.
 * Contexte : safety_trip() est utilisable en ISR ; le reste s'appelle depuis les tâches
 *            (safety_watchdog_poll depuis un timer indépendant de la boucle de contrôle).
 * Invariant : tout déclenchement coupe les sorties AVANT d'être signalé à la machine d'état.
 */
#pragma once

#include "hal_adc.h"
#include <stdint.h>

#define SAFETY_FAULT_OVERCURRENT (1u << 0)
#define SAFETY_FAULT_VBUS_LOW (1u << 1)
#define SAFETY_FAULT_VBUS_HIGH (1u << 2)
#define SAFETY_FAULT_DRIVER (1u << 3)
#define SAFETY_FAULT_ESTOP (1u << 4)
#define SAFETY_FAULT_WATCHDOG (1u << 5)
#define SAFETY_FAULT_MEASUREMENT (1u << 6)
#define SAFETY_FAULT_OUTPUTS (1u << 7)

/* Silence maximal de la boucle de contrôle (période nominale : 1 ms). */
#define SAFETY_LOOP_TIMEOUT_MS 50u

typedef struct {
    float i_max_amp;
    float vbus_min_v;
    float vbus_max_v;
} safety_limits_t;

/* Fonction pure : causes de défaut présentes dans une mesure. */
uint32_t safety_check(const hal_adc_meas_t *meas, const safety_limits_t *limits);

/* Branche les entrées GPIO et remet la surveillance à zéro. */
void safety_init(void);
/* Coupe les sorties et mémorise la cause. */
void safety_trip(uint32_t cause);
/* Retourne les causes mémorisées et les efface. */
uint32_t safety_take_pending(void);
uint32_t safety_pending(void);
/* Causes toujours présentes sur les entrées GPIO. */
uint32_t safety_live_inputs(void);
void safety_heartbeat(uint32_t now_ms);
void safety_watchdog_poll(uint32_t now_ms);
