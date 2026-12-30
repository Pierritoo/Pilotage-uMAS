/*
 * Rôle : SPWM centrée sur trois phases décalées de 120° électriques. Fonction pure.
 * État : INTERFACE SEULE, implémentation à l'étape 3 (SVPWM en option plus tard).
 * Unités : rad électriques, V (amplitude crête phase-neutre), rapport cyclique sans unité.
 * Convention : d = 0,5 + (V / Vbus)·cos(θ - k·2π/3), k = 0 (A), 1 (B), 2 (C),
 *              puis bornage dans [duty_min, duty_max] (bootstrap et dead-time).
 * Contexte : tâche ou ISR. Invariant : vbus_v <= 0 donne trois duty à 0,5.
 */
#pragma once

typedef struct {
    float a;
    float b;
    float c;
} modulation_duty_t;

modulation_duty_t modulation_spwm(float theta_e_rad, float amplitude_v, float vbus_v,
                                  float duty_min, float duty_max);
