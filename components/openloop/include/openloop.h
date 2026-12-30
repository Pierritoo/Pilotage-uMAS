/*
 * Rôle : générateur d'angle électrique (rampe de fréquence, loi V/f, alignement).
 * État : INTERFACE SEULE, implémentation aux étapes 3 et 4.
 * Unités : rad électriques, Hz, V, s. theta_e_rad est dans [0, 2π[.
 * Convention : f_e_hz > 0 fait croître theta_e_rad. theta = 0 : axe de la phase A.
 * Contexte : tâche de contrôle. Invariant : |df_e/dt| <= accélération maximale.
 */
#pragma once

typedef struct {
    float accel_hz_s;
    float v_per_hz;
    float boost_v;
    float v_max_v;
} openloop_config_t;

typedef struct {
    float theta_e_rad;
    float f_e_hz;
} openloop_state_t;

/* θ += 2π·f·dt, f rejoignant f_target_hz à l'accélération maximale. */
void openloop_step(openloop_state_t *state, const openloop_config_t *cfg, float f_target_hz,
                   float dt_s);
/* Amplitude de tension de phase : min(boost + v_per_hz·|f|, v_max). */
float openloop_voltage_v(const openloop_config_t *cfg, float f_e_hz);
