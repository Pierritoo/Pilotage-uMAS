/*
 * Rôle : protocole de l'interface web. Traite les messages du navigateur et arrête le moteur
 *        si la page qui l'a lancé ne donne plus signe de vie.
 * Contexte : web_handle et web_client_closed depuis la tâche HTTP, web_deadman_poll depuis une
 *            tâche à part. Sans dépendance ESP-IDF ; web_server_esp.c fait le lien réseau.
 * Invariant : le moteur n'est commandé que par les lignes de la console (cli_execute).
 *
 * Messages reçus : "?" état (et signe de vie), "?p" paramètres, "?bye" page masquée ou fermée,
 * tout le reste est une ligne de console. Chaque message reçoit une réponse JSON.
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

/* La page interroge toutes les 100 ms ; au-delà de ce silence, le moteur qu'elle pilote s'arrête.
 */
#define WEB_DEADMAN_MS 1500u
/* Taille minimale de la réponse : assez pour tous les paramètres. */
#define WEB_OUT_MAX 8192

void web_handle(int client, char *msg, uint32_t now_ms, char *out, size_t cap);
void web_client_closed(int client);
void web_deadman_poll(uint32_t now_ms);

/* Fournis par web_server_esp.c sur cible, par les tests sur PC. */
void web_port_lock(void);
void web_port_unlock(void);
