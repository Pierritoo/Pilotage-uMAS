#include "params.h"

#include "nvs.h"

#define NVS_NAMESPACE "pilotage"
#define NVS_KEY "params"

bool params_storage_save(void)
{
    uint8_t blob[PARAMS_BLOB_MAX_BYTES];
    const size_t len = params_serialize(blob, sizeof(blob));
    nvs_handle_t h;
    if (len == 0 || nvs_open(NVS_NAMESPACE, NVS_READWRITE, &h) != ESP_OK) {
        return false;
    }
    const bool ok = nvs_set_blob(h, NVS_KEY, blob, len) == ESP_OK && nvs_commit(h) == ESP_OK;
    nvs_close(h);
    return ok;
}

bool params_storage_load(void)
{
    /* Marge pour relire une image écrite par une version ayant plus de paramètres. */
    uint8_t blob[PARAMS_BLOB_MAX_BYTES * 2];
    size_t len = sizeof(blob);
    nvs_handle_t h;
    if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &h) != ESP_OK) {
        return false;
    }
    const bool ok = nvs_get_blob(h, NVS_KEY, blob, &len) == ESP_OK;
    nvs_close(h);
    return ok && params_deserialize(blob, len);
}
