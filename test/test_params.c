#include "common.h"
#include <math.h>
#include <string.h>

void setUp(void)
{
    params_reset_defaults();
}
void tearDown(void) {}

static void test_table_is_valid(void)
{
    for (int i = 0; i < PARAM_COUNT; i++) {
        const param_desc_t *d = params_desc((param_id_t)i);
        TEST_ASSERT_TRUE_MESSAGE(d->min <= d->def && d->def <= d->max, d->name);
        TEST_ASSERT_EQUAL_INT_MESSAGE(i, params_find(d->name), d->name);
    }
    TEST_ASSERT_NULL(params_check_consistency());
}

static void test_set_rejects_bad_values(void)
{
    TEST_ASSERT_FALSE(params_set(PARAM_SAFETY_I_MAX_A, NAN));
    TEST_ASSERT_FALSE(params_set(PARAM_SAFETY_I_MAX_A, INFINITY));
    TEST_ASSERT_FALSE(params_set(PARAM_SAFETY_I_MAX_A, 1000.0f));
    TEST_ASSERT_FALSE(params_set(PARAM_MOTOR_POLE_PAIRS, 2.5f));
    TEST_ASSERT_FALSE(params_set(PARAM_FEEDBACK_SOURCE, 1.0f));
    TEST_ASSERT_EQUAL_FLOAT(2.0f, params_get(PARAM_SAFETY_I_MAX_A));
}

static void test_serialize_roundtrip(void)
{
    uint8_t blob[PARAMS_BLOB_MAX_BYTES];
    TEST_ASSERT_TRUE(params_set(PARAM_OL_ACCEL_HZ_S, 7.5f));
    const size_t len = params_serialize(blob, sizeof(blob));
    params_reset_defaults();
    TEST_ASSERT_TRUE(params_deserialize(blob, len));
    TEST_ASSERT_EQUAL_FLOAT(7.5f, params_get(PARAM_OL_ACCEL_HZ_S));
}

static void test_deserialize_rejects_corruption(void)
{
    uint8_t blob[PARAMS_BLOB_MAX_BYTES];
    const size_t len = params_serialize(blob, sizeof(blob));
    TEST_ASSERT_FALSE(params_deserialize(blob, len - 1));
    TEST_ASSERT_FALSE(params_deserialize(blob, 4));
    blob[0] ^= 0xFF;
    TEST_ASSERT_FALSE(params_deserialize(blob, len));
}

static void test_consistency(void)
{
    TEST_ASSERT_TRUE(params_set(PARAM_SAFETY_VBUS_MIN_V, 30.0f));
    TEST_ASSERT_NOT_NULL(params_check_consistency());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_table_is_valid);
    RUN_TEST(test_set_rejects_bad_values);
    RUN_TEST(test_serialize_roundtrip);
    RUN_TEST(test_deserialize_rejects_corruption);
    RUN_TEST(test_consistency);
    return UNITY_END();
}
