/*
 * Table unique des paramètres : la seule source de vérité.
 *
 * X(identifiant, nom CLI, type, unité, min, max, défaut, verrou)
 *   type   : FLOAT, INT (entier), ENUM (entier nommé)
 *   verrou : LIVE (modifiable à tout moment) ou IDLE (seulement moteur à l'arrêt, désarmé)
 *
 * Les valeurs par défaut sont volontairement prudentes. Celles qui dépendent du moteur ou du
 * driver sont des hypothèses (docs/DECISIONS.md).
 */
#pragma once

/* clang-format off */
#define PARAMS_TABLE(X)                                                                        \
    /* Moteur */                                                                               \
    X(MOTOR_POLE_PAIRS, "motor.pole_pairs", INT, "-", 1, 100, 1, IDLE)                         \
    X(MOTOR_DIRECTION, "motor.direction", INT, "-", -1, 1, 1, IDLE)                            \
    X(MOTOR_PHASE_ORDER, "motor.phase_order", INT, "-", 0, 1, 0, IDLE)                         \
    /* PWM */                                                                                  \
    X(PWM_FREQ_HZ, "pwm.freq_hz", INT, "Hz", 10000, 40000, 20000, IDLE)                        \
    X(PWM_DEADTIME_NS, "pwm.deadtime_ns", INT, "ns", 200, 5000, 1000, IDLE)                    \
    X(PWM_DUTY_MIN, "pwm.duty_min", FLOAT, "-", 0.0f, 0.20f, 0.02f, IDLE)                      \
    X(PWM_DUTY_MAX, "pwm.duty_max", FLOAT, "-", 0.50f, 0.98f, 0.95f, IDLE)                     \
    /* Protections */                                                                          \
    X(SAFETY_I_MAX_A, "safety.i_max_a", FLOAT, "A", 0.1f, 50.0f, 2.0f, IDLE)                   \
    X(SAFETY_VBUS_MIN_V, "safety.vbus_min_v", FLOAT, "V", 5.0f, 60.0f, 10.0f, IDLE)            \
    X(SAFETY_VBUS_MAX_V, "safety.vbus_max_v", FLOAT, "V", 6.0f, 60.0f, 28.0f, IDLE)            \
    X(SAFETY_CMD_TIMEOUT_S, "safety.cmd_timeout_s", FLOAT, "s", 0.5f, 60.0f, 10.0f, IDLE)      \
    /* Alignement */                                                                           \
    X(ALIGN_I_MAX_A, "align.i_max_a", FLOAT, "A", 0.0f, 10.0f, 1.0f, IDLE)                     \
    X(ALIGN_I_A, "align.i_a", FLOAT, "A", 0.0f, 10.0f, 0.5f, LIVE)                             \
    X(ALIGN_TIME_S, "align.time_s", FLOAT, "s", 0.1f, 10.0f, 1.0f, LIVE)                       \
    /* Boucle ouverte */                                                                       \
    X(OL_F_MAX_HZ, "openloop.f_max_hz", FLOAT, "Hz", 0.1f, 500.0f, 20.0f, IDLE)                \
    X(OL_ACCEL_HZ_S, "openloop.accel_hz_s", FLOAT, "Hz/s", 0.1f, 100.0f, 2.0f, LIVE)           \
    X(VF_V_PER_HZ, "vf.v_per_hz", FLOAT, "V/Hz", 0.0f, 2.0f, 0.05f, LIVE)                      \
    X(VF_BOOST_V, "vf.boost_v", FLOAT, "V", 0.0f, 10.0f, 0.5f, LIVE)                           \
    X(VF_V_MAX_V, "vf.v_max_v", FLOAT, "V", 0.0f, 30.0f, 3.0f, IDLE)                           \
    /* Profil de position estimée */                                                           \
    X(PROF_V_MAX_DPS, "profile.v_max_dps", FLOAT, "deg/s", 1.0f, 3600.0f, 90.0f, LIVE)         \
    X(PROF_A_MAX_DPS2, "profile.a_max_dps2", FLOAT, "deg/s2", 1.0f, 36000.0f, 90.0f, LIVE)     \
    X(PROF_TOL_DEG, "profile.tol_deg", FLOAT, "deg", 0.01f, 45.0f, 1.0f, LIVE)                 \
    X(PROF_SETTLE_S, "profile.settle_s", FLOAT, "s", 0.0f, 10.0f, 0.2f, LIVE)                  \
    /* PID de position. FEEDBACK_SOURCE : 0 = none. encoder et bemf ne sont pas implémentés. */ \
    X(FEEDBACK_SOURCE, "feedback.source", ENUM, "-", 0, 0, 0, IDLE)                            \
    X(PID_POS_KP, "pid.pos.kp", FLOAT, "-", 0.0f, 1000.0f, 0.0f, LIVE)                         \
    X(PID_POS_KI, "pid.pos.ki", FLOAT, "1/s", 0.0f, 1000.0f, 0.0f, LIVE)                       \
    X(PID_POS_KD, "pid.pos.kd", FLOAT, "s", 0.0f, 100.0f, 0.0f, LIVE)                          \
    X(PID_POS_OUT_MIN, "pid.pos.out_min", FLOAT, "Hz", -500.0f, 0.0f, -5.0f, LIVE)             \
    X(PID_POS_OUT_MAX, "pid.pos.out_max", FLOAT, "Hz", 0.0f, 500.0f, 5.0f, LIVE)               \
    X(PID_POS_D_TAU_S, "pid.pos.d_tau_s", FLOAT, "s", 0.0f, 1.0f, 0.01f, LIVE)
/* clang-format on */
