#include "common.h"
#include <math.h>

static const safety_limits_t limits = {.i_max_amp = 2.0f, .vbus_min_v = 10.0f, .vbus_max_v = 28.0f};

void setUp(void)
{
    system_reset();
}
void tearDown(void) {}

static uint32_t check(float ia, float ib, float ic, float vbus, bool valid)
{
    const hal_adc_meas_t m = {ia, ib, ic, vbus, valid};
    return safety_check(&m, &limits);
}

static void test_thresholds(void)
{
    TEST_ASSERT_EQUAL_UINT32(0, check(2.0f, -2.0f, 0.0f, 10.0f, true));
    TEST_ASSERT_EQUAL_UINT32(SAFETY_FAULT_OVERCURRENT, check(2.1f, 0, 0, 24, true));
    TEST_ASSERT_EQUAL_UINT32(SAFETY_FAULT_OVERCURRENT, check(0, 0, -2.1f, 24, true));
    TEST_ASSERT_EQUAL_UINT32(SAFETY_FAULT_VBUS_LOW, check(0, 0, 0, 9.9f, true));
    TEST_ASSERT_EQUAL_UINT32(SAFETY_FAULT_VBUS_HIGH, check(0, 0, 0, 28.1f, true));
    TEST_ASSERT_EQUAL_UINT32(SAFETY_FAULT_MEASUREMENT, check(NAN, 0, 0, 24, true));
    TEST_ASSERT_EQUAL_UINT32(SAFETY_FAULT_MEASUREMENT, check(0, 0, 0, 24, false));
}

static void test_gpio_cuts_outputs_without_control_loop(void)
{
    TEST_ASSERT_TRUE(hal_pwm_enable());
    hal_gpio_sim_set(HAL_GPIO_ESTOP, true);
    TEST_ASSERT_FALSE(hal_pwm_outputs_active());
    TEST_ASSERT_FALSE(hal_pwm_enable());
    TEST_ASSERT_EQUAL_UINT32(SAFETY_FAULT_ESTOP, safety_pending());
}

static void test_loop_watchdog(void)
{
    safety_take_pending();
    safety_watchdog_poll(1000); /* pas encore de battement */
    TEST_ASSERT_EQUAL_UINT32(0, safety_pending());
    safety_heartbeat(1000);
    safety_watchdog_poll(1000 + SAFETY_LOOP_TIMEOUT_MS);
    safety_watchdog_poll(999); /* battement postérieur à la lecture de l'heure */
    TEST_ASSERT_EQUAL_UINT32(0, safety_pending());
    safety_watchdog_poll(1001 + SAFETY_LOOP_TIMEOUT_MS);
    TEST_ASSERT_EQUAL_UINT32(SAFETY_FAULT_WATCHDOG, safety_pending());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_thresholds);
    RUN_TEST(test_gpio_cuts_outputs_without_control_loop);
    RUN_TEST(test_loop_watchdog);
    return UNITY_END();
}
