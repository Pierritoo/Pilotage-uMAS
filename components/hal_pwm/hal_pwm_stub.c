/* Bouchon de l'étape 1 : mémorise l'état des sorties sans toucher au matériel. */
#include "hal_pwm.h"

#include <stdatomic.h>

static atomic_bool s_latched;
static atomic_bool s_active;

bool hal_pwm_has_power(void)
{
    return false;
}

bool hal_pwm_enable(void)
{
    if (atomic_load(&s_latched)) {
        return false;
    }
    atomic_store(&s_active, true);
    return true;
}

void hal_pwm_disable(void)
{
    atomic_store(&s_active, false);
}

void hal_pwm_emergency_off(void)
{
    atomic_store(&s_latched, true);
    atomic_store(&s_active, false);
}

void hal_pwm_clear_latch(void)
{
    atomic_store(&s_latched, false);
}

bool hal_pwm_outputs_active(void)
{
    return atomic_load(&s_active) && !atomic_load(&s_latched);
}
