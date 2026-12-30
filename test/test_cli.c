#include "cli.h"
#include "common.h"
#include <string.h>

static char s_out[8192];

static void capture(const char *text, void *ctx)
{
    strncat(s_out, text, sizeof(s_out) - strlen(s_out) - 1);
}

static const char *cli(const char *cmd)
{
    char line[CLI_LINE_MAX];
    strncpy(line, cmd, sizeof(line) - 1);
    line[sizeof(line) - 1] = '\0';
    s_out[0] = '\0';
    cli_execute(line, 0, capture, NULL);
    return s_out;
}

#define ASSERT_CONTAINS(cmd, expected)                                                             \
    TEST_ASSERT_NOT_NULL_MESSAGE(strstr(cli(cmd), expected), s_out)

void setUp(void)
{
    system_reset();
}
void tearDown(void) {}

static void test_pid_refused_without_feedback(void)
{
    ASSERT_CONTAINS("pid pos on", "REFUSE : feedback.source = none");
}

static void test_status_labels_estimate_and_simulation(void)
{
    ASSERT_CONTAINS("status", "pos_est");
    ASSERT_CONTAINS("status", "pas une mesure");
    ASSERT_CONTAINS("status", "SIMULEES");
}

static void test_set_validates(void)
{
    ASSERT_CONTAINS("set safety.i_max_a nan", "ERREUR");
    ASSERT_CONTAINS("set safety.i_max_a 999", "hors bornes");
    ASSERT_CONTAINS("set nope 1", "inconnu");
    ASSERT_CONTAINS("set feedback.source encoder", "seul `none`");
    TEST_ASSERT_EQUAL_FLOAT(2.0f, params_get(PARAM_SAFETY_I_MAX_A));
}

static void test_locked_while_armed(void)
{
    cli("enable");
    ASSERT_CONTAINS("set safety.i_max_a 5", "arreter d'abord");
    ASSERT_CONTAINS("save", "arreter d'abord");
    ASSERT_CONTAINS("defaults", "arreter d'abord");
    ASSERT_CONTAINS("set openloop.accel_hz_s 3", "openloop.accel_hz_s");
    TEST_ASSERT_EQUAL_FLOAT(2.0f, params_get(PARAM_SAFETY_I_MAX_A));
}

static void test_save_load(void)
{
    cli("set vf.boost_v 0.8");
    ASSERT_CONTAINS("save", "OK");
    cli("defaults");
    ASSERT_CONTAINS("load", "OK");
    TEST_ASSERT_EQUAL_FLOAT(0.8f, params_get(PARAM_VF_BOOST_V));
}

static void test_stop_never_refused(void)
{
    cli("enable");
    cli("speed 5");
    ASSERT_CONTAINS("stop now please really", "OK");
    TEST_ASSERT_FALSE(status().outputs_active);
}

static void test_garbage_is_not_a_keepalive(void)
{
    cli("enable");
    cli("speed 5");
    char junk[] = "blabla";
    cli_execute(junk, 9000, capture, NULL);
    motor_ctrl_tick(10001);
    TEST_ASSERT_EQUAL(MOTOR_STATE_IDLE, status().state);
}

static void test_line_editor(void)
{
    cli_line_t line = {0};
    const char *in = "stx\bop";
    while (*in != '\0') {
        TEST_ASSERT_EQUAL(CLI_FEED_NONE, cli_line_feed(&line, *in++));
    }
    TEST_ASSERT_EQUAL(CLI_FEED_LINE, cli_line_feed(&line, '\r'));
    TEST_ASSERT_EQUAL_STRING("stop", line.buf);
    TEST_ASSERT_EQUAL(CLI_FEED_STOP, cli_line_feed(&line, 0x03));
    for (int i = 0; i < CLI_LINE_MAX + 5; i++) {
        cli_line_feed(&line, 'a');
    }
    TEST_ASSERT_EQUAL(CLI_FEED_TOO_LONG, cli_line_feed(&line, '\n'));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_pid_refused_without_feedback);
    RUN_TEST(test_status_labels_estimate_and_simulation);
    RUN_TEST(test_set_validates);
    RUN_TEST(test_locked_while_armed);
    RUN_TEST(test_save_load);
    RUN_TEST(test_stop_never_refused);
    RUN_TEST(test_garbage_is_not_a_keepalive);
    RUN_TEST(test_line_editor);
    return UNITY_END();
}
