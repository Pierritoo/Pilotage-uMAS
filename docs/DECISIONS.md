# Décisions et hypothèses

## ADR-1 : matériel inconnu, hypothèses isolées
**Contexte.** Moteur, driver, mesure de courant et alimentation ne sont pas précisés.
**Décision.** Driver à entrées haut et bas séparées, enable actif haut, défaut actif bas, dead-time 1000 ns ; 2 phases de courant mesurées ; bus 24 V (plage 10 à 28 V) ; limite 2 A ; 1 paire de pôles par défaut ; porteuse 20 kHz. Toutes les valeurs chiffrées sont dans `params_table.h`.
**Conséquences.** À remplacer avant de brancher la puissance. Le nombre de paires de pôles fausse la position estimée tant qu'il n'est pas renseigné.

## ADR-2 : étape 1 sans matériel, mesures simulées
**Contexte.** La machine d'état et les protections doivent pouvoir être validées sans puissance.
**Décision.** `hal_*` sont des bouchons ; `sim` injecte courants, tension, défaut et arrêt d'urgence. `enable` est refusé si un `hal_pwm` réel coexistait avec des mesures simulées.
**Conséquences.** L'étape 1 se valide sur une carte ESP32-S3 nue. La commande `sim` disparaît avec les vrais HAL.

## ADR-3 : armement explicite
**Contexte.** Aucun mouvement ne doit résulter d'une commande isolée.
**Décision.** `align` et `speed` exigent `enable`. `stop`, `disable`, un défaut ou le silence de consigne désarment.
**Conséquences.** Une commande de plus à taper, mais aucun redémarrage implicite.

## ADR-4 : deux watchdogs distincts
**Contexte.** Le cahier des charges demande `FAULT` si le watchdog est perdu, et `IDLE` si la consigne n'est plus rafraîchie.
**Décision.** Silence de la boucle de contrôle : `FAULT`. Silence de l'opérateur (10 s, toute commande reconnue ou ligne vide le relance) : `IDLE`.
**Conséquences.** En rotation, il faut appuyer sur Entrée au moins toutes les 10 s. Réglable avec `safety.cmd_timeout_s` (60 s au plus).

## ADR-5 : alignement borné dans le temps
**Contexte.** Un courant continu maintenu échauffe le moteur.
**Décision.** `align` seul revient à `IDLE` après `align.time_s`. `speed` depuis `IDLE` passe toujours par `ALIGN`.
**Conséquences.** Le courant d'alignement n'est pas encore régulé : à traiter à l'étape 3.

## ADR-6 : protections échantillonnées à 1 kHz
**Contexte.** L'ADC n'est pas encore écrit.
**Décision.** La surintensité est testée dans la boucle de contrôle. Défaut driver et arrêt d'urgence passent par interruption.
**Conséquences.** 1 ms est trop lent pour protéger des transistors sur court-circuit. L'étape 2 doit traiter l'ADC en DMA et, de préférence, la coupure matérielle (entrée fault du MCPWM). La protection contre le court-circuit reste du ressort du driver.

## ADR-7 : stockage des paramètres
**Contexte.** La table évoluera d'une version à l'autre.
**Décision.** Une image NVS unique, chaque valeur repérée par l'empreinte de son nom, revalidée au chargement. Chargée au démarrage.
**Conséquences.** Les réglages survivent à l'ajout de paramètres ; un paramètre renommé reprend son défaut. `save` n'est permis que désarmé, car l'écriture flash suspend l'exécution.

## ADR-8 : interface web par-dessus la console
**Contexte.** Pierre demande une plateforme hébergée sur l'ESP32 pour piloter en temps réel, donner des consignes et déboguer.
**Décision.** L'ESP32 crée son propre point d'accès (un seul appareil, mot de passe tiré au premier démarrage et affiché sur la série). La page envoie des lignes de console : aucune seconde logique de commande. La télémétrie est interrogée à 10 Hz, et cette interrogation sert de signe de vie. La page qui a lancé un mouvement doit parler toutes les 1,5 s, sinon arrêt ; masquer ou fermer la page arrête aussi.
**Conséquences.** Une page ouverte qui ne pilote pas ne relance aucun watchdog. Verrouiller le téléphone arrête le moteur. Le bouton ARRÊT est logiciel : il ne remplace pas un arrêt d'urgence matériel. Pas de HTTPS : la protection est celle du WPA2.
