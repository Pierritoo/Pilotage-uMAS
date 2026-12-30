#include "common.h"

#include "web.h"

#include <string.h>

#define PAGE 4
#define OTHER 5

static char s_out[WEB_OUT_MAX];

static const char *send(int client, const char *text, uint32_t now_ms)
{
    char msg[128];
    snprintf(msg, sizeof(msg), "%s", text);
    web_handle(client, msg, now_ms, s_out, sizeof(s_out));
    return s_out;
}

void setUp(void)
{
    system_reset();
    web_client_closed(PAGE);
    web_client_closed(OTHER);
}

void tearDown(void) {}

static void start_from_page(void)
{
    send(PAGE, "enable", 0);
    send(PAGE, "speed 5", 0);
    TEST_ASSERT_EQUAL(MOTOR_STATE_ALIGN, status().state);
}

static void test_status_and_params_are_reported(void)
{
    TEST_ASSERT_NOT_NULL(strstr(send(PAGE, "?", 0), "\"state\":\"IDLE\",\"armed\":0"));
    TEST_ASSERT_NOT_NULL(strstr(send(PAGE, "?p", 0), "[\"openloop.f_max_hz\",20,\"Hz\""));
    TEST_ASSERT_EQUAL_STRING("]}", s_out + strlen(s_out) - 2);
}

static void test_command_output_is_escaped_json(void)
{
    TEST_ASSERT_NOT_NULL(strstr(send(PAGE, "a\"b\\", 0), "\"cmd\":\"a\\\"b\\\\\""));
    TEST_ASSERT_NOT_NULL(strstr(s_out, "ERREUR"));
}

static void test_silent_page_stops_the_motor_it_started(void)
{
    start_from_page();
    send(PAGE, "?", 1000);
    web_deadman_poll(1000 + WEB_DEADMAN_MS);
    TEST_ASSERT_EQUAL(MOTOR_STATE_ALIGN, status().state);
    web_deadman_poll(1001 + WEB_DEADMAN_MS);
    TEST_ASSERT_EQUAL(MOTOR_STATE_IDLE, status().state);
    TEST_ASSERT_FALSE(status().armed);
}

static void test_another_client_cannot_keep_it_alive(void)
{
    start_from_page();
    send(OTHER, "?", 2000);
    web_deadman_poll(2000);
    TEST_ASSERT_EQUAL(MOTOR_STATE_IDLE, status().state);
}

static void test_closing_or_hiding_the_page_stops(void)
{
    start_from_page();
    web_client_closed(OTHER);
    TEST_ASSERT_EQUAL(MOTOR_STATE_ALIGN, status().state);
    send(PAGE, "?bye", 10);
    TEST_ASSERT_EQUAL(MOTOR_STATE_IDLE, status().state);
}

static void test_watching_page_does_not_touch_serial_motion(void)
{
    motor_ctrl_enable(0);
    motor_ctrl_speed(5.0f, 0);
    send(PAGE, "?", 100);
    web_deadman_poll(5000);
    web_client_closed(PAGE);
    TEST_ASSERT_EQUAL(MOTOR_STATE_ALIGN, status().state);
    /* et ne relance pas le watchdog de consigne de la console série */
    motor_ctrl_tick(10001);
    TEST_ASSERT_EQUAL(MOTOR_STATE_IDLE, status().state);
}

static void test_refused_motion_does_not_take_ownership(void)
{
    motor_ctrl_enable(0);
    motor_ctrl_speed(5.0f, 0);
    TEST_ASSERT_NOT_NULL(strstr(send(PAGE, "speed 999", 0), "ERREUR"));
    web_client_closed(PAGE);
    TEST_ASSERT_EQUAL(MOTOR_STATE_ALIGN, status().state);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_status_and_params_are_reported);
    RUN_TEST(test_command_output_is_escaped_json);
    RUN_TEST(test_silent_page_stops_the_motor_it_started);
    RUN_TEST(test_another_client_cannot_keep_it_alive);
    RUN_TEST(test_closing_or_hiding_the_page_stops);
    RUN_TEST(test_watching_page_does_not_touch_serial_motion);
    RUN_TEST(test_refused_motion_does_not_take_ownership);
    return UNITY_END();
}
