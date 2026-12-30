/*
 * Rôle : courants de phase et tension bus, calibration des offsets.
 * Unités : ampères (positif = courant entrant dans le moteur), volts.
 * Étape 1 : BOUCHON qui renvoie des mesures SIMULÉES, modifiables par la commande `sim`.
 * Contexte : hal_adc_read() est appelé par la tâche de contrôle.
 * Invariant : des mesures simulées ne doivent jamais accompagner un hal_pwm qui commande
 *             réellement la puissance (motor_ctrl le refuse).
 */
#pragma once

#include <stdbool.h>

typedef struct {
    float i_a_amp;
    float i_b_amp;
    float i_c_amp; /* reconstruit : -(i_a + i_b), deux phases mesurées (hypothèse) */
    float vbus_v;
    bool valid; /* false : mesure indisponible, à traiter comme un défaut */
} hal_adc_meas_t;

/* Tension bus simulée au démarrage. */
#define HAL_ADC_SIM_VBUS_V 24.0f

bool hal_adc_is_simulated(void);
hal_adc_meas_t hal_adc_read(void);
/* Bouchon uniquement. */
void hal_adc_sim_set(float i_a_amp, float i_b_amp, float vbus_v);
