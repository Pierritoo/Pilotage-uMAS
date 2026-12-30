# Calibration

La puissance n'est pas encore pilotée : les procédures d'ordre des phases, d'alignement, de rampe et de limites de courant seront écrites avec les étapes 2 à 4.

## Validation de l'étape 1 (carte ESP32-S3 seule, rien de branché)

1. `idf.py -p <PORT> flash monitor`. Attendu : avertissement « mesures SIMULEES », puis `status` donne `IDLE (desarme)`, sorties coupées.
2. `speed 5` : refusé. `enable`, puis `speed 5` : `ALIGN`, puis `RUN` après 1 s.
3. Attendre 10 s sans rien taper : retour à `IDLE`.
4. Relancer, taper Échap : arrêt immédiat.
5. Relancer, puis pour chacun de `sim ia 3`, `sim vbus 5`, `sim vbus 30`, `sim fault 1`, `sim estop 1` : `FAULT`. `fault clear` est refusé tant que la cause est là, accepté après retour à la normale (`sim ia 0`, `sim vbus 24`, `sim fault 0`, `sim estop 0`).
6. `pid pos on` : refusé avec explication.
7. `set vf.boost_v 0.8`, `save`, redémarrer la carte, `get vf.boost_v` : 0.8.
