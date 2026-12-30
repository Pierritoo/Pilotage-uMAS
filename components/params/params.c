#include "params.h"

#include <math.h>
#include <string.h>

#define PARAMS_BLOB_MAGIC 0x314D5250u /* "PRM1" */

#define PARAM_AS_DESC(id, name, type, unit, min, max, def, lock)                                   \
    {name, PARAM_TYPE_##type, unit, (float)(min), (float)(max), (float)(def), PARAM_LOCK_##lock},
static const param_desc_t s_desc[PARAM_COUNT] = {PARAMS_TABLE(PARAM_AS_DESC)};
#undef PARAM_AS_DESC

#define PARAM_AS_VALUE(id, name, type, unit, min, max, def, lock) (float)(def),
static float s_value[PARAM_COUNT] = {PARAMS_TABLE(PARAM_AS_VALUE)};
#undef PARAM_AS_VALUE

void params_reset_defaults(void)
{
    for (int i = 0; i < PARAM_COUNT; i++) {
        s_value[i] = s_desc[i].def;
    }
}

const param_desc_t *params_desc(param_id_t id)
{
    return &s_desc[id];
}

param_id_t params_find(const char *name)
{
    for (int i = 0; i < PARAM_COUNT; i++) {
        if (strcmp(s_desc[i].name, name) == 0) {
            return (param_id_t)i;
        }
    }
    return PARAM_COUNT;
}

float params_get(param_id_t id)
{
    return s_value[id];
}

bool params_set(param_id_t id, float value)
{
    if (id >= PARAM_COUNT || !isfinite(value)) {
        return false;
    }
    const param_desc_t *d = &s_desc[id];
    if (value < d->min || value > d->max) {
        return false;
    }
    if (d->type != PARAM_TYPE_FLOAT && value != floorf(value)) {
        return false;
    }
    s_value[id] = value;
    return true;
}

const char *params_check_consistency(void)
{
    if (s_value[PARAM_MOTOR_DIRECTION] == 0.0f) {
        return "motor.direction doit valoir -1 ou 1";
    }
    if (s_value[PARAM_SAFETY_VBUS_MIN_V] >= s_value[PARAM_SAFETY_VBUS_MAX_V]) {
        return "safety.vbus_min_v doit etre inferieur a safety.vbus_max_v";
    }
    if (s_value[PARAM_ALIGN_I_MAX_A] > s_value[PARAM_SAFETY_I_MAX_A]) {
        return "align.i_max_a doit etre inferieur ou egal a safety.i_max_a";
    }
    if (s_value[PARAM_ALIGN_I_A] > s_value[PARAM_ALIGN_I_MAX_A]) {
        return "align.i_a doit etre inferieur ou egal a align.i_max_a";
    }
    return NULL;
}

/* FNV-1a 32 bits. */
static uint32_t name_hash(const char *s)
{
    uint32_t h = 2166136261u;
    while (*s != '\0') {
        h = (h ^ (uint8_t)*s++) * 16777619u;
    }
    return h;
}

size_t params_serialize(uint8_t *buf, size_t capacity)
{
    if (capacity < PARAMS_BLOB_MAX_BYTES) {
        return 0;
    }
    const uint32_t header[2] = {PARAMS_BLOB_MAGIC, PARAM_COUNT};
    memcpy(buf, header, sizeof(header));
    size_t pos = sizeof(header);
    for (int i = 0; i < PARAM_COUNT; i++) {
        const uint32_t h = name_hash(s_desc[i].name);
        memcpy(buf + pos, &h, sizeof(h));
        memcpy(buf + pos + 4, &s_value[i], sizeof(float));
        pos += 8;
    }
    return pos;
}

bool params_deserialize(const uint8_t *buf, size_t len)
{
    uint32_t header[2];
    if (len < sizeof(header)) {
        return false;
    }
    memcpy(header, buf, sizeof(header));
    if (header[0] != PARAMS_BLOB_MAGIC || (len - sizeof(header)) / 8 != header[1] ||
        (len - sizeof(header)) % 8 != 0) {
        return false;
    }
    params_reset_defaults();
    for (size_t pos = sizeof(header); pos < len; pos += 8) {
        uint32_t h;
        float value;
        memcpy(&h, buf + pos, sizeof(h));
        memcpy(&value, buf + pos + 4, sizeof(value));
        for (int i = 0; i < PARAM_COUNT; i++) {
            if (name_hash(s_desc[i].name) == h) {
                (void)params_set((param_id_t)i, value);
                break;
            }
        }
    }
    return true;
}
