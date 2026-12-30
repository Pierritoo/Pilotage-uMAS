/* Verrou de motor_ctrl sur cible. */
#include "motor_ctrl.h"

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

static StaticSemaphore_t s_storage;
static SemaphoreHandle_t s_mutex;

/* Créé avant app_main, donc avant toute concurrence. */
__attribute__((constructor)) static void motor_port_create(void)
{
    s_mutex = xSemaphoreCreateMutexStatic(&s_storage);
}

void motor_port_lock(void)
{
    xSemaphoreTake(s_mutex, portMAX_DELAY);
}

void motor_port_unlock(void)
{
    xSemaphoreGive(s_mutex);
}
