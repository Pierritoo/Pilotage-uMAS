#include "web_server.h"

#include "web.h"

#include "cli.h"

#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "nvs.h"

#include <string.h>
#include <unistd.h>

#define WEB_SSID "uMAS"
#define WEB_PASSWORD_LEN 10
#define WEB_CHANNEL 1
/* Un seul appareil à la fois : un seul opérateur. */
#define WEB_MAX_STATIONS 1
#define WEB_ORIGIN "http://192.168.4.1"
#define WEB_DEADMAN_PERIOD_MS 100
#define WEB_DEADMAN_STACK_BYTES 3072
#define WEB_DEADMAN_PRIORITY 6
#define WEB_CORE 0
#define NVS_NAMESPACE "web"
#define NVS_KEY "password"

static const char *TAG = "web";

extern const char index_html_start[] asm("_binary_index_html_start");

static StaticSemaphore_t s_storage;
static SemaphoreHandle_t s_mutex;

void web_port_lock(void)
{
    xSemaphoreTake(s_mutex, portMAX_DELAY);
}

void web_port_unlock(void)
{
    xSemaphoreGive(s_mutex);
}

static uint32_t now_ms(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000);
}

/* Mot de passe propre à la carte, tiré une fois puis relu : aucun secret dans le dépôt.
 * À appeler radio démarrée, sinon le générateur n'est pas réellement aléatoire. */
static void load_password(char out[WEB_PASSWORD_LEN + 1])
{
    static const char alphabet[] = "abcdefghjkmnpqrstuvwxyz23456789";
    nvs_handle_t h;
    ESP_ERROR_CHECK(nvs_open(NVS_NAMESPACE, NVS_READWRITE, &h));
    size_t len = WEB_PASSWORD_LEN + 1;
    if (nvs_get_str(h, NVS_KEY, out, &len) != ESP_OK || len != WEB_PASSWORD_LEN + 1) {
        for (int i = 0; i < WEB_PASSWORD_LEN; i++) {
            out[i] = alphabet[esp_random() % (sizeof(alphabet) - 1)];
        }
        out[WEB_PASSWORD_LEN] = '\0';
        ESP_ERROR_CHECK(nvs_set_str(h, NVS_KEY, out));
        ESP_ERROR_CHECK(nvs_commit(h));
    }
    nvs_close(h);
}

static void wifi_start(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_ap();
    const wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA)); /* démarre la radio sans rien émettre */
    ESP_ERROR_CHECK(esp_wifi_start());

    char password[WEB_PASSWORD_LEN + 1];
    load_password(password);

    wifi_config_t cfg = {.ap = {.ssid = WEB_SSID,
                                .ssid_len = sizeof(WEB_SSID) - 1,
                                .channel = WEB_CHANNEL,
                                .authmode = WIFI_AUTH_WPA2_PSK,
                                .max_connection = WEB_MAX_STATIONS}};
    memcpy(cfg.ap.password, password, WEB_PASSWORD_LEN);
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &cfg));
    ESP_LOGW(TAG, "Wi-Fi \"%s\", mot de passe \"%s\", puis %s", WEB_SSID, password, WEB_ORIGIN);
}

static esp_err_t page_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, index_html_start, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t ws_handler(httpd_req_t *req)
{
    if (req->method == HTTP_GET) {
        /* Refuse une page venue d'ailleurs qui tenterait de piloter le moteur. */
        char origin[sizeof(WEB_ORIGIN) + 1];
        if (httpd_req_get_hdr_value_str(req, "Origin", origin, sizeof(origin)) != ESP_OK ||
            strcmp(origin, WEB_ORIGIN) != 0) {
            return ESP_FAIL;
        }
        return ESP_OK;
    }
    char msg[CLI_LINE_MAX + 1];
    httpd_ws_frame_t in = {0};
    esp_err_t err = httpd_ws_recv_frame(req, &in, 0);
    if (err != ESP_OK || in.type != HTTPD_WS_TYPE_TEXT || in.len >= sizeof(msg)) {
        return ESP_FAIL; /* ferme la connexion, donc arrête le moteur piloté par ce client */
    }
    in.payload = (uint8_t *)msg;
    err = httpd_ws_recv_frame(req, &in, in.len);
    if (err != ESP_OK) {
        return err;
    }
    msg[in.len] = '\0';

    static char reply[WEB_OUT_MAX]; /* une seule tâche HTTP */
    web_handle(httpd_req_to_sockfd(req), msg, now_ms(), reply, sizeof(reply));
    httpd_ws_frame_t out = {
        .type = HTTPD_WS_TYPE_TEXT, .payload = (uint8_t *)reply, .len = strlen(reply)};
    return httpd_ws_send_frame(req, &out);
}

static void on_close(httpd_handle_t server, int fd)
{
    web_client_closed(fd);
    close(fd);
}

static void deadman_task(void *arg)
{
    (void)arg;
    for (;;) {
        web_deadman_poll(now_ms());
        vTaskDelay(pdMS_TO_TICKS(WEB_DEADMAN_PERIOD_MS));
    }
}

void web_server_start(void)
{
    s_mutex = xSemaphoreCreateMutexStatic(&s_storage);
    wifi_start();

    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.core_id = WEB_CORE;
    cfg.stack_size = 8192;
    cfg.lru_purge_enable = true;
    cfg.close_fn = on_close;
    httpd_handle_t server;
    ESP_ERROR_CHECK(httpd_start(&server, &cfg));
    const httpd_uri_t page = {.uri = "/", .method = HTTP_GET, .handler = page_handler};
    const httpd_uri_t ws = {
        .uri = "/ws", .method = HTTP_GET, .handler = ws_handler, .is_websocket = true};
    ESP_ERROR_CHECK(httpd_register_uri_handler(server, &page));
    ESP_ERROR_CHECK(httpd_register_uri_handler(server, &ws));

    xTaskCreatePinnedToCore(deadman_task, "web_dm", WEB_DEADMAN_STACK_BYTES, NULL,
                            WEB_DEADMAN_PRIORITY, NULL, WEB_CORE);
}
