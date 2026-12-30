#include "cli.h"

#include "hal_adc.h"
#include "hal_gpio.h"
#include "motor_ctrl.h"
#include "params.h"
#include "safety.h"
#include "sensor_pos.h"

#include <math.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CLI_MAX_ARGS 4
#define CLI_OUT_MAX 192

typedef struct {
    cli_write_fn write;
    void *ctx;
    uint32_t now_ms;
} cli_io_t;

static void out(const cli_io_t *io, const char *fmt, ...) __attribute__((format(printf, 2, 3)));

static void out(const cli_io_t *io, const char *fmt, ...)
{
    char text[CLI_OUT_MAX];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(text, sizeof(text), fmt, ap);
    va_end(ap);
    io->write(text, io->ctx);
}

static bool parse_float(const char *s, float *value)
{
    char *end = NULL;
    const float v = strtof(s, &end);
    if (end == s || *end != '\0' || !isfinite(v)) {
        return false;
    }
    *value = v;
    return true;
}

static void report(const cli_io_t *io, motor_result_t r)
{
    static const char *const text[] = {
        [MOTOR_OK] = "OK",
        [MOTOR_ERR_STATE] = "ERREUR : commande impossible dans cet etat",
        [MOTOR_ERR_NOT_ARMED] = "ERREUR : moteur desarme, taper `enable`",
        [MOTOR_ERR_FAULT] = "ERREUR : defaut ou mesure hors plage, voir `status`",
        [MOTOR_ERR_RANGE] = "ERREUR : consigne hors bornes",
        [MOTOR_ERR_CONFIG] = "ERREUR : configuration interdite",
    };
    out(io, "%s\n", text[r]);
}

static void print_faults(const cli_io_t *io, uint32_t mask)
{
    static const char *const names[] = {"surintensite",    "vbus_basse",          "vbus_haute",
                                        "defaut_driver",   "arret_urgence",       "watchdog_boucle",
                                        "mesure_invalide", "sorties_verrouillees"};
    out(io, "defauts     :");
    if (mask == 0) {
        out(io, " aucun");
    }
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        if (mask & (1u << i)) {
            out(io, " %s", names[i]);
        }
    }
    out(io, "\n");
}

static void cmd_status(const cli_io_t *io)
{
    motor_status_t s;
    motor_ctrl_get_status(&s);
    out(io, "etat        : %s%s\n", motor_state_name(s.state), s.armed ? " (arme)" : " (desarme)");
    out(io, "sorties     : %s\n", s.outputs_active ? "actives" : "coupees");
    print_faults(io, s.fault_mask);
    out(io, "f_e_cmd     : %.2f Hz\n", (double)s.f_cmd_hz);
    out(io, "pos_cmd     : %.2f deg (consigne)\n", (double)s.pos_cmd_deg);
    out(io, "pos_est     : %.2f deg (estimee, pas une mesure)\n", (double)s.pos_est_deg);
    out(io, "mesures     : ia=%.2f A ib=%.2f A ic=%.2f A vbus=%.2f V%s\n", (double)s.meas.i_a_amp,
        (double)s.meas.i_b_amp, (double)s.meas.i_c_amp, (double)s.meas.vbus_v,
        hal_adc_is_simulated() ? " [SIMULEES, aucune puissance]" : "");
}

static void print_param(const cli_io_t *io, param_id_t id)
{
    const param_desc_t *d = params_desc(id);
    out(io, "%-22s = %-10g %-6s [%g .. %g] defaut %g%s\n", d->name, (double)params_get(id), d->unit,
        (double)d->min, (double)d->max, (double)d->def,
        d->lock == PARAM_LOCK_IDLE ? " (a l'arret)" : "");
}

/* Vrai si le moteur est au repos et désarmé : réglages verrouillables et flash autorisés. */
static bool at_rest(void)
{
    motor_status_t s;
    motor_ctrl_get_status(&s);
    return (s.state == MOTOR_STATE_IDLE || s.state == MOTOR_STATE_FAULT) && !s.armed;
}

static bool require_rest(const cli_io_t *io)
{
    if (at_rest()) {
        return true;
    }
    out(io, "ERREUR : moteur a arreter d'abord (`disable`)\n");
    return false;
}

static void cmd_set(const cli_io_t *io, const char *name, const char *text)
{
    const param_id_t id = params_find(name);
    if (id == PARAM_COUNT) {
        out(io, "ERREUR : parametre inconnu\n");
        return;
    }
    float value;
    if (id == PARAM_FEEDBACK_SOURCE && strcmp(text, "none") == 0) {
        value = 0.0f;
    } else if (id == PARAM_FEEDBACK_SOURCE && !parse_float(text, &value)) {
        out(io, "ERREUR : seul `none` est implemente\n");
        return;
    } else if (!parse_float(text, &value)) {
        out(io, "ERREUR : nombre invalide\n");
        return;
    }
    if (params_desc(id)->lock == PARAM_LOCK_IDLE && !require_rest(io)) {
        return;
    }
    if (!params_set(id, value)) {
        out(io, "ERREUR : valeur hors bornes\n");
        return;
    }
    print_param(io, id);
    const char *problem = params_check_consistency();
    if (problem != NULL) {
        out(io, "ATTENTION : %s (`enable` sera refuse)\n", problem);
    }
}

static bool cmd_sim(const cli_io_t *io, int argc, char **argv)
{
    if (!hal_adc_is_simulated() || argc != 3) {
        return false;
    }
    float v;
    if (!parse_float(argv[2], &v)) {
        return false;
    }
    hal_adc_meas_t m = hal_adc_read();
    if (strcmp(argv[1], "ia") == 0) {
        hal_adc_sim_set(v, m.i_b_amp, m.vbus_v);
    } else if (strcmp(argv[1], "ib") == 0) {
        hal_adc_sim_set(m.i_a_amp, v, m.vbus_v);
    } else if (strcmp(argv[1], "vbus") == 0) {
        hal_adc_sim_set(m.i_a_amp, m.i_b_amp, v);
    } else if (strcmp(argv[1], "fault") == 0) {
        hal_gpio_sim_set(HAL_GPIO_DRIVER_FAULT, v != 0.0f);
    } else if (strcmp(argv[1], "estop") == 0) {
        hal_gpio_sim_set(HAL_GPIO_ESTOP, v != 0.0f);
    } else {
        return false;
    }
    out(io, "OK (simulation)\n");
    return true;
}

static void cmd_help(const cli_io_t *io)
{
    static const char *const lines[] = {
        "help | status\n",
        "get [param] | set <param> <valeur> | save | load | defaults\n",
        "enable | disable | stop (ou Ctrl-C / Echap) | fault clear\n",
        "align <A> | speed <Hz electriques> | pos <deg> | zero\n",
        "pid pos on|off | log on|off\n",
        "sim ia|ib|vbus <valeur> | sim fault|estop 0|1\n",
        "En ALIGN ou RUN, une ligne (meme vide) relance le watchdog de consigne.\n",
    };
    for (size_t i = 0; i < sizeof(lines) / sizeof(lines[0]); i++) {
        out(io, "%s", lines[i]);
    }
}

static int split(char *line, char **argv)
{
    int argc = 0;
    for (char *tok = strtok(line, " \t"); tok != NULL; tok = strtok(NULL, " \t")) {
        if (argc == CLI_MAX_ARGS) {
            return CLI_MAX_ARGS + 1;
        }
        argv[argc++] = tok;
    }
    return argc;
}

static void execute(char *line, uint32_t now_ms, cli_write_fn write, void *ctx)
{
    const cli_io_t io = {.write = write, .ctx = ctx, .now_ms = now_ms};
    char *argv[CLI_MAX_ARGS];
    const int argc = split(line, argv);
    if (argc == 0) {
        motor_ctrl_keepalive(now_ms);
        return;
    }
    if (argc > CLI_MAX_ARGS) {
        out(&io, "ERREUR : trop d'arguments\n");
        return;
    }
    const char *cmd = argv[0];
    float value;

    if (argc == 1 && strcmp(cmd, "help") == 0) {
        cmd_help(&io);
    } else if (argc == 1 && strcmp(cmd, "status") == 0) {
        cmd_status(&io);
    } else if (argc == 1 && strcmp(cmd, "enable") == 0) {
        const motor_result_t r = motor_ctrl_enable(now_ms);
        report(&io, r);
        if (r == MOTOR_ERR_CONFIG && params_check_consistency() != NULL) {
            out(&io, "%s\n", params_check_consistency());
        }
    } else if (argc == 1 && strcmp(cmd, "disable") == 0) {
        report(&io, motor_ctrl_disable());
    } else if (argc == 2 && strcmp(cmd, "fault") == 0 && strcmp(argv[1], "clear") == 0) {
        report(&io, motor_ctrl_fault_clear());
    } else if (argc == 2 && strcmp(cmd, "speed") == 0 && parse_float(argv[1], &value)) {
        report(&io, motor_ctrl_speed(value, now_ms));
    } else if (argc == 2 && strcmp(cmd, "align") == 0 && parse_float(argv[1], &value)) {
        report(&io, motor_ctrl_align(value, now_ms));
    } else if (argc == 1 && strcmp(cmd, "zero") == 0) {
        motor_ctrl_zero();
        out(&io, "OK\n");
    } else if (argc == 1 && strcmp(cmd, "get") == 0) {
        for (int i = 0; i < PARAM_COUNT; i++) {
            print_param(&io, (param_id_t)i);
        }
    } else if (argc == 2 && strcmp(cmd, "get") == 0) {
        const param_id_t id = params_find(argv[1]);
        if (id == PARAM_COUNT) {
            out(&io, "ERREUR : parametre inconnu\n");
        } else {
            print_param(&io, id);
        }
    } else if (argc == 3 && strcmp(cmd, "set") == 0) {
        cmd_set(&io, argv[1], argv[2]);
    } else if (argc == 1 && strcmp(cmd, "save") == 0) {
        if (require_rest(&io)) {
            out(&io, params_storage_save() ? "OK\n" : "ERREUR : ecriture NVS\n");
        }
    } else if (argc == 1 && strcmp(cmd, "load") == 0) {
        if (require_rest(&io)) {
            out(&io, params_storage_load() ? "OK\n" : "ERREUR : rien de valide en NVS\n");
        }
    } else if (argc == 1 && strcmp(cmd, "defaults") == 0) {
        if (require_rest(&io)) {
            params_reset_defaults();
            out(&io, "OK (non sauvegarde)\n");
        }
    } else if (argc == 2 && strcmp(cmd, "pos") == 0 && parse_float(argv[1], &value)) {
        out(&io, "ERREUR : profil de position pas encore disponible (etape 4)\n");
    } else if (argc == 3 && strcmp(cmd, "pid") == 0 && strcmp(argv[1], "pos") == 0 &&
               strcmp(argv[2], "on") == 0) {
        if (params_get(PARAM_FEEDBACK_SOURCE) == 0.0f || !sensor_pos_available()) {
            out(&io, "REFUSE : feedback.source = none. Sans capteur, la position estimee n'est que "
                     "la commande integree ; le PID ne peut pas agir dessus.\n");
        } else {
            out(&io, "ERREUR : PID pas encore disponible (etape 5)\n");
        }
    } else if (argc == 3 && strcmp(cmd, "pid") == 0 && strcmp(argv[1], "pos") == 0 &&
               strcmp(argv[2], "off") == 0) {
        out(&io, "OK (PID inactif)\n");
    } else if (argc == 2 && strcmp(cmd, "log") == 0 && strcmp(argv[1], "off") == 0) {
        out(&io, "OK (telemetrie inactive)\n");
    } else if (argc == 2 && strcmp(cmd, "log") == 0 && strcmp(argv[1], "on") == 0) {
        out(&io, "ERREUR : telemetrie pas encore disponible (etape 6)\n");
    } else if (strcmp(cmd, "sim") == 0 && cmd_sim(&io, argc, argv)) {
        /* traité */
    } else {
        out(&io, "ERREUR : commande inconnue ou arguments invalides (`help`)\n");
        return;
    }
    /* Seule une commande reconnue vaut signe de vie. */
    motor_ctrl_keepalive(now_ms);
}

void cli_execute(char *line, uint32_t now_ms, cli_write_fn write, void *ctx)
{
    /* Un arrêt n'attend jamais la fin d'une autre commande. */
    const char *first = line + strspn(line, " \t");
    if (strncmp(first, "stop", 4) == 0 &&
        (first[4] == '\0' || first[4] == ' ' || first[4] == '\t')) {
        const cli_io_t io = {.write = write, .ctx = ctx, .now_ms = now_ms};
        report(&io, motor_ctrl_stop());
        return;
    }
    cli_port_lock();
    execute(line, now_ms, write, ctx);
    cli_port_unlock();
}
