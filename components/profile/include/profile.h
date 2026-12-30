/*
 * Rôle : trajectoire trapézoïdale en angle mécanique, vitesse et accélération limitées.
 * État : INTERFACE SEULE, implémentation à l'étape 4.
 * Unités : deg, deg/s, deg/s², s. La sortie pilote la fréquence du générateur d'angle :
 *          f_e_hz = v_dps / 360 · paires de pôles.
 * Contexte : tâche de contrôle. Invariant : |v| <= v_max et |dv/dt| <= a_max.
 */
#pragma once

#include <stdbool.h>

typedef struct {
    float v_max_dps;
    float a_max_dps2;
} profile_limits_t;

typedef struct {
    float pos_deg;
    float v_dps;
} profile_state_t;

/* Avance d'un pas vers target_deg ; true quand la cible est atteinte à vitesse nulle. */
bool profile_step(profile_state_t *state, const profile_limits_t *limits, float target_deg,
                  float dt_s);
