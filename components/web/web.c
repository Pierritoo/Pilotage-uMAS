#include "web.h"

#include "cli.h"
#include "hal_adc.h"
#include "motor_ctrl.h"
#include "params.h"

#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define NO_CLIENT (-1)
#define CLI_CAPTURE_MAX 4096

/* Client qui a lancé le mouvement en cours, protégé par web_port_lock(). */
static int s_owner = NO_CLIENT;
static uint32_t s_last_ping_ms;

typedef struct {
    char *buf;
    size_t cap;
    size_t len;
} sink_t;

static void put(sink_t *s, const char *fmt, ...) __attribute__((format(printf, 2, 3)));

static void put(sink_t *s, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    const int n = vsnprintf(s->buf + s->len, s->cap - s->len, fmt, ap);
    va_end(ap);
    if (n > 0) {
        s->len = s->len + (size_t)n < s->cap ? s->len + (size_t)n : s->cap - 1;
    }
}

static void put_string(sink_t *s, const char *text)
{
    put(s, "\"");
    for (; *text != '\0'; text++) {
        const unsigned char c = (unsigned char)*text;
        if (c == '"' || c == '\\') {
            put(s, "\\%c", c);
        } else if (c == '\n') {
            put(s, "\\n");
        } else if (c >= 0x20 && c < 0x7F) {
            put(s, "%c", c);
        } else {
            /* La saisie peut contenir des octets non ASCII : la réponse doit rester du JSON. */
            put(s, "?");
        }
    }
    put(s, "\"");
}

static void capture(const char *text, void *ctx)
{
    put((sink_t *)ctx, "%s", text);
}

/* À appeler sous web_port_lock(). */
static void stop_and_release(void)
{
    motor_ctrl_stop();
    s_owner = NO_CLIENT;
}

static void reply_status(int client, uint32_t now_ms, sink_t *o)
{
    web_port_lock();
    const bool mine = client == s_owner;
    if (mine) {
        s_last_ping_ms = now_ms;
        motor_ctrl_keepalive(now_ms);
    }
    web_port_unlock();

    motor_status_t s;
    motor_ctrl_get_status(&s);
    put(o, "{\"t\":\"s\",\"state\":\"%s\",\"armed\":%d,\"out\":%d,\"faults\":%u,\"sim\":%d,",
        motor_state_name(s.state), s.armed, s.outputs_active, (unsigned)s.fault_mask,
        hal_adc_is_simulated());
    put(o, "\"mine\":%d,\"f\":%.2f,\"pc\":%.2f,\"pe\":%.2f,", mine, (double)s.f_cmd_hz,
        (double)s.pos_cmd_deg, (double)s.pos_est_deg);
    put(o, "\"ia\":%.3f,\"ib\":%.3f,\"ic\":%.3f,\"vbus\":%.2f}", (double)s.meas.i_a_amp,
        (double)s.meas.i_b_amp, (double)s.meas.i_c_amp, (double)s.meas.vbus_v);
}

static void reply_params(sink_t *o)
{
    put(o, "{\"t\":\"p\",\"p\":[");
    for (int i = 0; i < PARAM_COUNT; i++) {
        const param_desc_t *d = params_desc((param_id_t)i);
        put(o, "%s[\"%s\",%g,\"%s\",%g,%g,%d]", i ? "," : "", d->name,
            (double)params_get((param_id_t)i), d->unit, (double)d->min, (double)d->max,
            d->lock == PARAM_LOCK_IDLE);
    }
    put(o, "]}");
}

static void run_line(int client, char *line, uint32_t now_ms, sink_t *o)
{
    static char text[CLI_CAPTURE_MAX]; /* tâche HTTP uniquement */
    char echo[CLI_LINE_MAX];
    char verb[8] = "";
    if (strlen(line) >= CLI_LINE_MAX) {
        put(o, "{\"t\":\"log\",\"cmd\":\"\",\"out\":\"ERREUR : ligne trop longue\\n\"}");
        return;
    }
    strcpy(echo, line);
    (void)sscanf(line, "%7s", verb);

    sink_t out_text = {.buf = text, .cap = sizeof(text)};
    text[0] = '\0';
    cli_execute(line, now_ms, capture, &out_text); /* découpe `line` sur place */

    const bool motion = strcmp(verb, "speed") == 0 || strcmp(verb, "align") == 0;
    web_port_lock();
    if (motion && strncmp(text, "OK", 2) == 0) {
        s_owner = client;
        s_last_ping_ms = now_ms;
    } else if (strcmp(verb, "stop") == 0 || strcmp(verb, "disable") == 0) {
        s_owner = NO_CLIENT;
    }
    web_port_unlock();

    put(o, "{\"t\":\"log\",\"cmd\":");
    put_string(o, echo);
    put(o, ",\"out\":");
    put_string(o, text);
    put(o, "}");
}

void web_handle(int client, char *msg, uint32_t now_ms, char *out, size_t cap)
{
    sink_t o = {.buf = out, .cap = cap};
    out[0] = '\0';
    if (strcmp(msg, "?") == 0) {
        reply_status(client, now_ms, &o);
    } else if (strcmp(msg, "?p") == 0) {
        reply_params(&o);
    } else if (strcmp(msg, "?bye") == 0) {
        web_client_closed(client);
        put(&o, "{\"t\":\"bye\"}");
    } else {
        run_line(client, msg, now_ms, &o);
    }
}

void web_client_closed(int client)
{
    web_port_lock();
    if (client == s_owner) {
        stop_and_release();
    }
    web_port_unlock();
}

void web_deadman_poll(uint32_t now_ms)
{
    web_port_lock();
    if (s_owner != NO_CLIENT) {
        motor_status_t s;
        motor_ctrl_get_status(&s);
        if (s.state != MOTOR_STATE_ALIGN && s.state != MOTOR_STATE_RUN) {
            s_owner = NO_CLIENT;
        } else if ((int32_t)(now_ms - s_last_ping_ms) > (int32_t)WEB_DEADMAN_MS) {
            stop_and_release();
        }
    }
    web_port_unlock();
}
