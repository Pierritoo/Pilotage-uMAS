/*
 * Rôle : trois paires PWM complémentaires (MCPWM, dead-time matériel) et coupure des sorties.
 * Étape 1 : BOUCHON. Aucune broche n'est configurée, aucun signal n'est produit.
 * Contexte : enable/disable depuis les tâches ; emergency_off utilisable en ISR.
 * Invariants :
 *  - au démarrage, les sorties sont coupées ;
 *  - après hal_pwm_emergency_off(), hal_pwm_enable() échoue jusqu'à hal_pwm_clear_latch().
 */
#pragma once

#include <stdbool.h>

/* false tant que le composant ne peut pas commander d'étage de puissance. */
bool hal_pwm_has_power(void);
bool hal_pwm_enable(void);
void hal_pwm_disable(void);
void hal_pwm_emergency_off(void);
void hal_pwm_clear_latch(void);
bool hal_pwm_outputs_active(void);
