#include "common.h"

void setUp(void)
{
    system_reset();
}
void tearDown(void) {}

/* Fait tourner la boucle de contrôle de `from` à `to` (ms). */
static void run(uint32_t from, uint32_t to)
{
    for (uint32_t t = from; t <= to; t += MOTOR_CTRL_PERIOD_MS) {
        motor_ctrl_tick(t);
    }
}

static void assert_off(motor_state_t state)
{
    TEST_ASSERT_EQUAL(state, status().state);
    TEST_ASSERT_FALSE(status().outputs_active);
    TEST_ASSERT_FALSE(status().armed);
}

static void test_boot_is_idle_off_and_disarmed(void)
{
    assert_off(MOTOR_STATE_IDLE);
    TEST_ASSERT_EQUAL(MOTOR_ERR_NOT_ARMED, motor_ctrl_speed(1.0f, 0));
    TEST_ASSERT_EQUAL(MOTOR_ERR_NOT_ARMED, motor_ctrl_align(0.5f, 0));
    run(0, 100);
    assert_off(MOTOR_STATE_IDLE);
}

static void test_speed_aligns_then_runs(void)
{
    TEST_ASSERT_EQUAL(MOTOR_OK, motor_ctrl_enable(0));
    TEST_ASSERT_FALSE(status().outputs_active);
    TEST_ASSERT_EQUAL(MOTOR_OK, motor_ctrl_speed(5.0f, 0));
    TEST_ASSERT_EQUAL(MOTOR_STATE_ALIGN, status().state);
    run(0, 999);
    TEST_ASSERT_EQUAL(MOTOR_STATE_ALIGN, status().state);
    run(1000, 1000);
    TEST_ASSERT_EQUAL(MOTOR_STATE_RUN, status().state);
    TEST_ASSERT_TRUE(status().outputs_active);
}

static void test_align_alone_returns_to_idle(void)
{
    motor_ctrl_enable(0);
    TEST_ASSERT_EQUAL(MOTOR_OK, motor_ctrl_align(0.5f, 0));
    run(0, 1001);
    TEST_ASSERT_EQUAL(MOTOR_STATE_IDLE, status().state);
    TEST_ASSERT_FALSE(status().outputs_active);
}

static void test_command_bounds(void)
{
    motor_ctrl_enable(0);
    TEST_ASSERT_EQUAL(MOTOR_ERR_RANGE, motor_ctrl_speed(20.1f, 0));
    TEST_ASSERT_EQUAL(MOTOR_ERR_RANGE, motor_ctrl_speed(0.0f, 0));
    TEST_ASSERT_EQUAL(MOTOR_ERR_RANGE, motor_ctrl_align(1.1f, 0));
    TEST_ASSERT_EQUAL(MOTOR_ERR_RANGE, motor_ctrl_align(-0.5f, 0));
    TEST_ASSERT_FALSE(status().outputs_active);
}

static void test_stop_cuts_immediately(void)
{
    motor_ctrl_enable(0);
    motor_ctrl_speed(5.0f, 0);
    motor_ctrl_stop();
    assert_off(MOTOR_STATE_IDLE);
}

static void test_command_watchdog_returns_to_idle(void)
{
    motor_ctrl_enable(0);
    motor_ctrl_speed(5.0f, 0);
    run(0, 8000);
    motor_ctrl_keepalive(8000);
    run(8001, 18000);
    TEST_ASSERT_EQUAL(MOTOR_STATE_RUN, status().state);
    run(18001, 18001);
    assert_off(MOTOR_STATE_IDLE);
}

static void expect_fault(uint32_t cause)
{
    motor_ctrl_tick(10);
    assert_off(MOTOR_STATE_FAULT);
    TEST_ASSERT_BITS(cause, cause, status().fault_mask);
}

static void start(void)
{
    TEST_ASSERT_EQUAL(MOTOR_OK, motor_ctrl_enable(0));
    TEST_ASSERT_EQUAL(MOTOR_OK, motor_ctrl_speed(5.0f, 0));
}

static void test_fault_overcurrent(void)
{
    start();
    hal_adc_sim_set(3.0f, 0.0f, 24.0f);
    expect_fault(SAFETY_FAULT_OVERCURRENT);
}

static void test_fault_vbus(void)
{
    start();
    hal_adc_sim_set(0.0f, 0.0f, 8.0f);
    expect_fault(SAFETY_FAULT_VBUS_LOW);
}

static void test_fault_driver_and_estop(void)
{
    start();
    hal_gpio_sim_set(HAL_GPIO_DRIVER_FAULT, true);
    TEST_ASSERT_FALSE(status().outputs_active); /* avant même la boucle */
    expect_fault(SAFETY_FAULT_DRIVER);
}

static void test_fault_loop_watchdog(void)
{
    start();
    motor_ctrl_tick(1);
    safety_watchdog_poll(1000);
    TEST_ASSERT_FALSE(status().outputs_active);
    expect_fault(SAFETY_FAULT_WATCHDOG);
}

static void test_fault_needs_explicit_clear(void)
{
    start();
    hal_gpio_sim_set(HAL_GPIO_ESTOP, true);
    expect_fault(SAFETY_FAULT_ESTOP);
    TEST_ASSERT_EQUAL(MOTOR_ERR_FAULT, motor_ctrl_fault_clear()); /* encore enfoncé */
    hal_gpio_sim_set(HAL_GPIO_ESTOP, false);
    motor_ctrl_tick(20);
    TEST_ASSERT_EQUAL(MOTOR_ERR_FAULT, motor_ctrl_enable(20));
    TEST_ASSERT_EQUAL(MOTOR_ERR_FAULT, motor_ctrl_speed(5.0f, 20));
    motor_ctrl_stop();
    motor_ctrl_disable();
    assert_off(MOTOR_STATE_FAULT);
    TEST_ASSERT_EQUAL(MOTOR_OK, motor_ctrl_fault_clear());
    assert_off(MOTOR_STATE_IDLE);
    TEST_ASSERT_EQUAL(MOTOR_OK, motor_ctrl_enable(30));
}

static void test_enable_refused(void)
{
    hal_adc_sim_set(0.0f, 0.0f, 5.0f);
    TEST_ASSERT_EQUAL(MOTOR_ERR_FAULT, motor_ctrl_enable(0));
    assert_off(MOTOR_STATE_IDLE);
    hal_adc_sim_set(0.0f, 0.0f, 24.0f);
    params_set(PARAM_ALIGN_I_A, 5.0f);
    TEST_ASSERT_EQUAL(MOTOR_ERR_CONFIG, motor_ctrl_enable(0));
}

static void test_align_current_rechecked_when_changed_live(void)
{
    motor_ctrl_enable(0);
    params_set(PARAM_ALIGN_I_A, 5.0f);
    TEST_ASSERT_EQUAL(MOTOR_ERR_RANGE, motor_ctrl_speed(5.0f, 0));
}

static void test_estop_held_at_boot(void)
{
    hal_gpio_sim_set(HAL_GPIO_ESTOP, true);
    safety_init();
    motor_ctrl_init();
    assert_off(MOTOR_STATE_FAULT);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_boot_is_idle_off_and_disarmed);
    RUN_TEST(test_speed_aligns_then_runs);
    RUN_TEST(test_align_alone_returns_to_idle);
    RUN_TEST(test_command_bounds);
    RUN_TEST(test_stop_cuts_immediately);
    RUN_TEST(test_command_watchdog_returns_to_idle);
    RUN_TEST(test_fault_overcurrent);
    RUN_TEST(test_fault_vbus);
    RUN_TEST(test_fault_driver_and_estop);
    RUN_TEST(test_fault_loop_watchdog);
    RUN_TEST(test_fault_needs_explicit_clear);
    RUN_TEST(test_enable_refused);
    RUN_TEST(test_align_current_rechecked_when_changed_live);
    RUN_TEST(test_estop_held_at_boot);
    return UNITY_END();
}
