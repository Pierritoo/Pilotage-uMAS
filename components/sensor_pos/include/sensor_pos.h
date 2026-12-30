/*
 * Rôle : interface de mesure de position (encodeur, Hall ou BEMF plus tard).
 * Unités : degrés mécaniques.
 * Contexte : tâche de contrôle.
 * Invariant : tant que sensor_pos_available() est faux, aucune position n'est « mesurée ».
 */
#pragma once

#include <stdbool.h>

bool sensor_pos_available(void);
/* false et *theta_m_deg inchangé si aucune mesure. */
bool sensor_pos_read(float *theta_m_deg);
