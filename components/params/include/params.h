/*
 * Rôle : valeurs courantes des paramètres, bornes, (dé)sérialisation et stockage NVS.
 * Unités : celles de params_table.h.
 * Contexte : tâches uniquement, jamais en ISR. Chaque valeur est un float 32 bits aligné,
 *            lu et écrit atomiquement sur l'ESP32-S3.
 * Invariant : une valeur courante est toujours finie et dans ses bornes.
 */
#pragma once

#include "params_table.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PARAM_AS_ID(id, ...) PARAM_##id,
typedef enum { PARAMS_TABLE(PARAM_AS_ID) PARAM_COUNT } param_id_t;
#undef PARAM_AS_ID

typedef enum { PARAM_TYPE_FLOAT, PARAM_TYPE_INT, PARAM_TYPE_ENUM } param_type_t;
typedef enum { PARAM_LOCK_LIVE, PARAM_LOCK_IDLE } param_lock_t;

typedef struct {
    const char *name;
    param_type_t type;
    const char *unit;
    float min;
    float max;
    float def;
    param_lock_t lock;
} param_desc_t;

/* Taille maximale d'une image sérialisée. */
#define PARAMS_BLOB_MAX_BYTES (8u + 8u * PARAM_COUNT)

void params_reset_defaults(void);
const param_desc_t *params_desc(param_id_t id);
/* Retourne PARAM_COUNT si le nom est inconnu. */
param_id_t params_find(const char *name);
float params_get(param_id_t id);
/* Refuse (false) une valeur non finie, hors bornes, ou non entière pour INT/ENUM. */
bool params_set(param_id_t id, float value);
/* Vérifie les relations entre paramètres. NULL si tout va bien, sinon le message d'erreur. */
const char *params_check_consistency(void);

/* Image portable : chaque valeur est repérée par une empreinte de son nom, ce qui permet
 * d'ajouter ou de retirer des paramètres sans perdre les réglages sauvegardés. */
size_t params_serialize(uint8_t *buf, size_t capacity);
/* Repart des défauts puis applique les entrées connues et valides. false si image invalide. */
bool params_deserialize(const uint8_t *buf, size_t len);

/* Stockage non volatil (params_nvs.c sur cible, bouchon dans les tests). Écrit en flash :
 * à n'appeler que moteur à l'arrêt. */
bool params_storage_save(void);
bool params_storage_load(void);
