/*
 * Rôle : enable du driver, entrée défaut du driver, arrêt d'urgence.
 * Étape 1 : BOUCHON. Aucune broche n'est configurée ; `sim` simule les deux entrées.
 * Contexte : le rappel d'entrée est appelé en ISR sur cible (donc sans log ni blocage).
 */
#pragma once

#include <stdbool.h>

typedef enum { HAL_GPIO_DRIVER_FAULT, HAL_GPIO_ESTOP } hal_gpio_input_t;
typedef void (*hal_gpio_isr_cb_t)(hal_gpio_input_t input);

/* cb est appelé à chaque activation d'une entrée. */
void hal_gpio_init(hal_gpio_isr_cb_t cb);
/* Niveau logique actuel : true = défaut présent ou arrêt enfoncé. */
bool hal_gpio_input_active(hal_gpio_input_t input);
/* Bouchon uniquement. */
void hal_gpio_sim_set(hal_gpio_input_t input, bool active);
