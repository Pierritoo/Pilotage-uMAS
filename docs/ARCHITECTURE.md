# Architecture

## Modules

| Composant | Rôle | État à l'étape 1 |
|---|---|---|
| `main` | initialisation, tâches | fait |
| `params` | table unique, bornes, NVS | fait |
| `safety` | défauts, coupure, watchdog de boucle | fait |
| `motor_ctrl` | machine d'état, validation des consignes | fait (sans génération d'angle) |
| `cli` | console série | fait |
| `web` | point d'accès Wi-Fi, page et WebSocket | fait |
| `hal_pwm`, `hal_adc`, `hal_gpio` | matériel | bouchons |
| `sensor_pos` | capteur de position | interface, aucun capteur |
| `openloop`, `modulation`, `profile`, `pid` | commande | interfaces seules |

## Flux de données

```
série ─> cli ─> motor_ctrl (validation) ─> motor_sm ─> hal_pwm
navigateur ─> web ─┘ (mêmes lignes de console)
hal_adc ─> safety_check ─┐
hal_gpio (ISR) ──────────┼─> safety_trip ─> hal_pwm_emergency_off
timer watchdog ──────────┘        └─> motor_ctrl_tick ─> motor_sm (FAULT)
```

## Tâches et périodes

| Contexte | Cœur, priorité | Période | Travail |
|---|---|---|---|
| `control` | 1, 20 | 1 ms | protections, watchdog de consigne, fin d'alignement |
| timer `loop_wdt` | tâche esp_timer | 10 ms | coupe si `control` se tait plus de 50 ms |
| watchdog de tâches ESP-IDF | | 2 s | reset si `control` reste bloquée |
| `cli` | 0, 5 | scrutation 20 ms | console, annonce des changements d'état |
| `httpd` | 0 | à la demande | page et messages de l'interface web |
| `web_dm` | 0, 6 | 100 ms | arrêt si la page qui pilote se tait |

## Machine d'état

| Depuis | Événement | Vers |
|---|---|---|
| `INIT` | fin d'initialisation | `IDLE` |
| `IDLE` armé | `align`, `speed` | `ALIGN` |
| `ALIGN` | durée écoulée, avec `speed` en attente | `RUN` |
| `ALIGN` | durée écoulée, sans `speed` | `IDLE` |
| `ALIGN`, `RUN` | `stop`, `disable`, silence de consigne | `IDLE`, désarmé |
| tous | défaut | `FAULT`, désarmé |
| `FAULT` | `fault clear`, cause disparue | `IDLE` |

Toutes les transitions sont dans `motor_sm_dispatch()`, seul code qui active les sorties. La seule autre action sur la puissance est la coupure d'urgence de `safety_trip()`, qui verrouille `hal_pwm` jusqu'à `fault clear`.

## Testabilité

Tout ce qui n'est pas lié à ESP-IDF compile sur PC. Les fichiers `*_esp.c` et `params_nvs.c` contiennent les dépendances cible, remplacées dans `test/fakes.c`.
