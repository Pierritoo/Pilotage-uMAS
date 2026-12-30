/*
 * Rôle : point d'accès Wi-Fi, serveur HTTP et WebSocket de l'interface web.
 * Invariant : appelé après motor_ctrl_init(), ne commande rien au démarrage.
 */
#pragma once

void web_server_start(void);
