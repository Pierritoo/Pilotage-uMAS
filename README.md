# Pilotage μMAS

Firmware ESP32-S3 (ESP-IDF v5.x, C) pour piloter le moteur triphasé à flux axial μMAS, en boucle ouverte dans cette première version.

**État : étape 1 sur 7.** Squelette, table des paramètres, console, machine d'état et protections. **Aucune puissance** : PWM, ADC et GPIO sont des bouchons, aucune broche n'est configurée et les mesures sont simulées.

## Matériel

| Élément | Hypothèse actuelle (voir `docs/DECISIONS.md`) |
|---|---|
| MCU | ESP32-S3 |
| Puissance | 3 demi-ponts, entrées PWM haut et bas, enable actif haut, défaut actif bas |
| Courant | 2 phases mesurées, la troisième reconstruite |
| Tension bus | 24 V nominal, diviseur résistif |
| Capteur de position | aucun |

> Avant tout branchement de puissance (étape 2) : l'enable et les entrées PWM du driver doivent avoir des résistances de tirage qui les maintiennent inactifs. Pendant le reset, les broches de l'ESP32 sont flottantes et le logiciel ne peut rien garantir.

## Compiler, flasher, tester

```sh
. $IDF_PATH/export.sh          # ESP-IDF v5.5
idf.py set-target esp32s3      # une seule fois
idf.py build
idf.py -p <PORT> flash monitor # quitter : Ctrl-]
```

Tests unitaires sur PC (sans ESP-IDF, télécharge Unity) :

```sh
cmake -S test -B build_test && cmake --build build_test
ctest --test-dir build_test --output-on-failure
```

Console sur UART0 à 115200 bauds. Pour l'USB natif, activer `CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG` (`idf.py menuconfig`).

## Interface web

1. Flasher, puis lire sur la console série la ligne `Wi-Fi "uMAS", mot de passe "..."`.
2. Se connecter à ce réseau (un seul appareil à la fois) et ouvrir http://192.168.4.1.

La page permet d'armer, de donner une vitesse ou un alignement, de suivre courants, tension et fréquence sur 30 s, de régler les paramètres et de taper des commandes de console. `ARRÊT` (ou Échap) coupe les sorties. La page qui a lancé un mouvement doit rester affichée : masquée, fermée ou muette 1,5 s, le moteur s'arrête. Ce bouton ne remplace pas un arrêt d'urgence matériel.

## Commandes

| Commande | Effet |
|---|---|
| `help`, `status` | aide, état complet |
| `get [param]`, `set <param> <valeur>` | lire, régler |
| `save`, `load`, `defaults` | stockage NVS (moteur désarmé) |
| `enable`, `disable` | armer, désarmer |
| `stop`, Ctrl-C ou Échap | coupure immédiate |
| `fault clear` | quitter `FAULT` une fois la cause disparue |
| `align <A>` | alignement, puis retour au repos après `align.time_s` |
| `speed <Hz>` | alignement puis rotation (fréquence électrique) |
| `zero` | origine de la position estimée |
| `pid pos on\|off` | `on` refusé tant que `feedback.source = none` |
| `pos <deg>`, `log on` | pas encore disponibles (étapes 4 et 6) |
| `sim ia\|ib\|vbus <v>`, `sim fault\|estop 0\|1` | injecter des mesures et des défauts simulés |

En `ALIGN` ou `RUN`, sans commande reconnue ni ligne vide pendant `safety.cmd_timeout_s` (10 s), le moteur revient au repos.

## Exemple de session

```
> speed 5
ERREUR : moteur desarme, taper `enable`
> enable
OK
> speed 5
OK
[etat] IDLE -> ALIGN
[etat] ALIGN -> RUN
> sim ia 3
OK (simulation)
[etat] RUN -> FAULT
> fault clear
ERREUR : defaut ou mesure hors plage, voir `status`
> sim ia 0
OK (simulation)
> fault clear
OK
```

Documentation : [architecture](docs/ARCHITECTURE.md), [décisions](docs/DECISIONS.md), [calibration](docs/CALIBRATION.md), [journal](docs/CHANGELOG.md).
