/*
 * Rôle : console série. cli_line assemble les octets, cli_execute interprète une ligne.
 *        Les deux sont sans dépendance ESP-IDF ; cli_task_esp.c fait le lien avec la série.
 * Contexte : tâches CLI et HTTP ; cli_port_lock() sérialise les commandes (sauf `stop`).
 * Invariant : la CLI n'agit sur le moteur que par l'API de motor_ctrl.
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

#define CLI_LINE_MAX 96

typedef void (*cli_write_fn)(const char *text, void *ctx);

typedef struct {
    char buf[CLI_LINE_MAX];
    size_t len;
    int overflow;
} cli_line_t;

typedef enum {
    CLI_FEED_NONE,
    CLI_FEED_LINE,     /* buf contient une ligne terminée (éventuellement vide) */
    CLI_FEED_STOP,     /* Ctrl-C ou Échap : arrêt immédiat, sans attendre Entrée */
    CLI_FEED_TOO_LONG, /* ligne trop longue, ignorée en entier */
} cli_feed_t;

cli_feed_t cli_line_feed(cli_line_t *line, char c);

/* Exécute une ligne (modifiée sur place) et écrit la réponse. */
void cli_execute(char *line, uint32_t now_ms, cli_write_fn write, void *ctx);

/* Fournis par cli_task_esp.c sur cible, par les tests sur PC. */
void cli_port_lock(void);
void cli_port_unlock(void);
