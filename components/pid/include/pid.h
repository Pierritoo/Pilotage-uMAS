/*
 * Rôle : PID générique réutilisable pour chaque boucle.
 * État : INTERFACE SEULE, implémentation à l'étape 5.
 * Unités : libres (celles de la boucle) ; dt_s explicite ; d_tau_s en secondes.
 * Invariants : sortie dans [out_min, out_max] ; anti-windup ; dérivée filtrée calculée sur la
 *              mesure et non sur l'erreur.
 * Contexte : une instance par boucle, utilisée par une seule tâche.
 */
#pragma once

typedef struct {
    float kp;
    float ki;
    float kd;
    float out_min;
    float out_max;
    float d_tau_s;
} pid_config_t;

typedef struct {
    float integral;
    float prev_measure;
    float d_filtered;
    float p_term;
    float d_term;
    float output;
} pid_state_t;

/* Activation sans saut : l'intégrale est initialisée pour reproduire current_output. */
void pid_activate(pid_state_t *state, const pid_config_t *cfg, float setpoint, float measure,
                  float current_output);
float pid_step(pid_state_t *state, const pid_config_t *cfg, float setpoint, float measure,
               float dt_s);
