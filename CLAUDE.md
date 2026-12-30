# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Projet

Firmware ESP32-S3 (ESP-IDF v5.x en C, pas Arduino) du moteur triphasé à flux axial μMAS. Le projet est rédigé en français ; les identifiants du code sont en anglais.

## Règles non négociables

- Ne jamais faire tourner le moteur sans l'accord explicite de Pierre : les essais sur matériel sont faits par Pierre.
- Livraison par étapes (1 squelette, 2 HAL, 3 SPWM et boucle ouverte, 4 rampe, V/f et profil, 5 PID, 6 télémétrie, 7 documentation). Ne pas commencer une étape avant que Pierre ait validé la précédente.
- Priorités : sécurité, puis lisibilité et modularité, puis fonctionnalités.
- Après chaque étape : compilation OK, tests OK, liste de ce qui reste à valider sur matériel, hypothèses prises.

## Commandes

```sh
idf.py build                                   # firmware (après . $IDF_PATH/export.sh)
idf.py -p <PORT> flash monitor
cmake -S test -B build_test && cmake --build build_test && ctest --test-dir build_test --output-on-failure
ctest --test-dir build_test -R motor           # un seul groupe de tests
clang-format -i $(git ls-files '*.c' '*.h')
```

## Architecture

Voir `docs/ARCHITECTURE.md`. À retenir :

- `motor_sm_dispatch()` est le seul endroit qui change d'état et active les sorties ; `safety_trip()` peut les couper directement.
- `components/params/include/params_table.h` est la source unique des paramètres.
- La logique reste sans dépendance ESP-IDF pour être testée sur PC ; les dépendances cible vont dans `*_esp.c`.
- `openloop`, `modulation`, `profile` et `pid` n'ont pour l'instant qu'un header.

## Conventions

- Unités dans les noms : `theta_e_rad`, `f_e_hz`, `i_a_amp`, `vbus_v`, `dt_s`.
- Pas de nombres magiques, pas de `malloc` en temps réel, pas de log en ISR.
- La position affichée est estimée (`pos_est`), jamais présentée comme mesurée.
- Commits petits et atomiques, Conventional Commits.
- À chaque changement : `README.md`, `docs/` (dont `CHANGELOG.md`).
