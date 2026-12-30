/* Remplaçants PC des parties liées à ESP-IDF. */
#include "cli.h"
#include "motor_ctrl.h"
#include "params.h"
#include "web.h"

static uint8_t s_blob[PARAMS_BLOB_MAX_BYTES];
static size_t s_blob_len;

void motor_port_lock(void) {}

void motor_port_unlock(void) {}

void cli_port_lock(void) {}

void cli_port_unlock(void) {}

void web_port_lock(void) {}

void web_port_unlock(void) {}

bool params_storage_save(void)
{
    s_blob_len = params_serialize(s_blob, sizeof(s_blob));
    return s_blob_len > 0;
}

bool params_storage_load(void)
{
    return s_blob_len > 0 && params_deserialize(s_blob, s_blob_len);
}
