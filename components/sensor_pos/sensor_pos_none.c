/* Aucun capteur. */
#include "sensor_pos.h"

bool sensor_pos_available(void)
{
    return false;
}

bool sensor_pos_read(float *theta_m_deg)
{
    (void)theta_m_deg;
    return false;
}
