/* Bouchon de l'étape 1 : entrées simulées. */
#include "hal_gpio.h"

#include <stddef.h>

static hal_gpio_isr_cb_t s_cb;
static volatile bool s_active[2];

void hal_gpio_init(hal_gpio_isr_cb_t cb)
{
    s_cb = cb;
}

bool hal_gpio_input_active(hal_gpio_input_t input)
{
    return s_active[input];
}

void hal_gpio_sim_set(hal_gpio_input_t input, bool active)
{
    s_active[input] = active;
    if (active && s_cb != NULL) {
        s_cb(input);
    }
}
