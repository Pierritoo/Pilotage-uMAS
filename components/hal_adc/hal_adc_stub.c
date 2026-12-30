/* Bouchon de l'étape 1 : mesures simulées. */
#include "hal_adc.h"

static volatile float s_i_a_amp;
static volatile float s_i_b_amp;
static volatile float s_vbus_v = HAL_ADC_SIM_VBUS_V;

bool hal_adc_is_simulated(void)
{
    return true;
}

hal_adc_meas_t hal_adc_read(void)
{
    const float i_a = s_i_a_amp;
    const float i_b = s_i_b_amp;
    return (hal_adc_meas_t){
        .i_a_amp = i_a,
        .i_b_amp = i_b,
        .i_c_amp = 0.0f - (i_a + i_b), /* évite d'afficher -0.00 */
        .vbus_v = s_vbus_v,
        .valid = true,
    };
}

void hal_adc_sim_set(float i_a_amp, float i_b_amp, float vbus_v)
{
    s_i_a_amp = i_a_amp;
    s_i_b_amp = i_b_amp;
    s_vbus_v = vbus_v;
}
