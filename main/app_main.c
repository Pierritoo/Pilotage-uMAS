/*
 * Initialisation et création des tâches. Aucune action moteur ici.
 *  - tâche contrôle : cœur 1, 1 kHz, abonnée au watchdog de tâches ;
 *  - tâche CLI      : cœur 0 ;
 *  - timer watchdog : surveille le battement de la tâche contrôle.
 */
#include "cli_task.h"
#include "motor_ctrl.h"
#include "params.h"
#include "safety.h"
#include "web_server.h"

#include "esp_log.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"

#define CONTROL_TASK_STACK_BYTES 4096
#define CONTROL_TASK_PRIORITY 20
#define CONTROL_TASK_CORE 1
#define LOOP_WATCHDOG_PERIOD_US 10000

static const char *TAG = "app";

static uint32_t now_ms(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000);
}

static void control_task(void *arg)
{
    (void)arg;
    ESP_ERROR_CHECK(esp_task_wdt_add(NULL));
    TickType_t wake = xTaskGetTickCount();
    for (;;) {
        motor_ctrl_tick(now_ms());
        esp_task_wdt_reset();
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(MOTOR_CTRL_PERIOD_MS));
    }
}

static void loop_watchdog_cb(void *arg)
{
    (void)arg;
    safety_watchdog_poll(now_ms());
}

static void storage_init(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
    if (!params_storage_load()) {
        ESP_LOGW(TAG, "aucun reglage sauvegarde : valeurs par defaut");
    }
}

void app_main(void)
{
    /* Les protections d'abord : sorties coupées avant toute autre initialisation. */
    safety_init();
    storage_init();
    motor_ctrl_init();

    xTaskCreatePinnedToCore(control_task, "control", CONTROL_TASK_STACK_BYTES, NULL,
                            CONTROL_TASK_PRIORITY, NULL, CONTROL_TASK_CORE);

    const esp_timer_create_args_t timer_args = {.callback = loop_watchdog_cb, .name = "loop_wdt"};
    esp_timer_handle_t timer;
    ESP_ERROR_CHECK(esp_timer_create(&timer_args, &timer));
    ESP_ERROR_CHECK(esp_timer_start_periodic(timer, LOOP_WATCHDOG_PERIOD_US));

    ESP_LOGW(TAG, "etape 1 : aucune puissance, mesures SIMULEES. `help` pour les commandes.");
    web_server_start();
    cli_task_start();
}
