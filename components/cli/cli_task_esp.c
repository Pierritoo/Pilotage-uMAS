#include "cli_task.h"

#include "cli.h"
#include "motor_ctrl.h"

#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "sdkconfig.h"

#include <stdio.h>
#include <string.h>

#if CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG
#include "driver/usb_serial_jtag.h"
#include "driver/usb_serial_jtag_vfs.h"
#else
#include "driver/uart.h"
#include "driver/uart_vfs.h"
#endif

#define CLI_TASK_STACK_BYTES 6144
#define CLI_TASK_PRIORITY 5
#define CLI_TASK_CORE 0
#define CLI_RX_BUFFER_BYTES 256
#define CLI_POLL_MS 20

static StaticSemaphore_t s_lock_storage;
static SemaphoreHandle_t s_lock;

/* Créé avant app_main, donc avant toute concurrence. */
__attribute__((constructor)) static void cli_port_create(void)
{
    s_lock = xSemaphoreCreateMutexStatic(&s_lock_storage);
}

void cli_port_lock(void)
{
    xSemaphoreTake(s_lock, portMAX_DELAY);
}

void cli_port_unlock(void)
{
    xSemaphoreGive(s_lock);
}

static void serial_init(void)
{
#if CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG
    usb_serial_jtag_driver_config_t cfg = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&cfg));
    usb_serial_jtag_vfs_use_driver();
#else
    ESP_ERROR_CHECK(
        uart_driver_install(CONFIG_ESP_CONSOLE_UART_NUM, CLI_RX_BUFFER_BYTES, 0, 0, NULL, 0));
    uart_vfs_dev_use_driver(CONFIG_ESP_CONSOLE_UART_NUM);
#endif
}

static int serial_read_byte(char *c)
{
#if CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG
    return usb_serial_jtag_read_bytes(c, 1, pdMS_TO_TICKS(CLI_POLL_MS));
#else
    return uart_read_bytes(CONFIG_ESP_CONSOLE_UART_NUM, c, 1, pdMS_TO_TICKS(CLI_POLL_MS));
#endif
}

static void write_stdout(const char *text, void *ctx)
{
    (void)ctx;
    fputs(text, stdout);
}

static void prompt(void)
{
    fputs("> ", stdout);
    fflush(stdout);
}

/* Signale les changements d'état non provoqués par la saisie (défaut, fin d'alignement, délai). */
static void announce_state_change(motor_state_t *last)
{
    motor_status_t s;
    motor_ctrl_get_status(&s);
    if (s.state != *last) {
        printf("\n[etat] %s -> %s\n", motor_state_name(*last), motor_state_name(s.state));
        *last = s.state;
        prompt();
    }
}

static void cli_task(void *arg)
{
    (void)arg;
    static cli_line_t line;
    bool previous_was_cr = false;
    motor_state_t last_state = MOTOR_STATE_IDLE;
    prompt();
    for (;;) {
        announce_state_change(&last_state);
        char c;
        if (serial_read_byte(&c) != 1) {
            continue;
        }
        /* Fin de ligne CR+LF : ignorer le LF. */
        const bool skip = previous_was_cr && c == '\n';
        previous_was_cr = c == '\r';
        if (skip) {
            continue;
        }
        const uint32_t now_ms = (uint32_t)(esp_timer_get_time() / 1000);
        switch (cli_line_feed(&line, c)) {
        case CLI_FEED_STOP:
            motor_ctrl_stop();
            fputs("\nSTOP : sorties coupees\n", stdout);
            prompt();
            break;
        case CLI_FEED_TOO_LONG:
            fputs("\nERREUR : ligne trop longue\n", stdout);
            prompt();
            break;
        case CLI_FEED_LINE:
            fputc('\n', stdout);
            cli_execute(line.buf, now_ms, write_stdout, NULL);
            prompt();
            break;
        case CLI_FEED_NONE:
            /* Écho de la saisie. */
            if (c == '\b' || c == 0x7F) {
                fputs("\b \b", stdout);
            } else {
                fputc(c, stdout);
            }
            fflush(stdout);
            break;
        }
    }
}

void cli_task_start(void)
{
    serial_init();
    xTaskCreatePinnedToCore(cli_task, "cli", CLI_TASK_STACK_BYTES, NULL, CLI_TASK_PRIORITY, NULL,
                            CLI_TASK_CORE);
}
