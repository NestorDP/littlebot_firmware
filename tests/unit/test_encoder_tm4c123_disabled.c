#include "unity.h"
#include "mock_tivaware.h"
#include "littlebot_hal/hardware_driver/encoder_tm4c123_tivaware.h"

void setUp(void) { MockTivaware_Reset(); }
void tearDown(void) {}

static void TestAllProfilesRejectedWithoutIo(void) {
    EncoderTm4c123 self = {0};
    EncoderTm4c123Config cfg = {.counts_per_wheel_rev=40U,.min_sample_interval_us=1000U,
        .max_sample_interval_us=100000U,.max_count_rate_hz=50U};
    for (unsigned side=0U; side<2U; ++side) {
        cfg.side = (EncoderSide)side;
        cfg.mode = ENCODER_MODE_CLOCK_DIRECTION;
        cfg.initial_hint = ENCODER_HINT_FORWARD;
        TEST_ASSERT_EQUAL_INT(ENCODER_TM4C123_ERROR_UNSUPPORTED, EncoderTm4c123_Init(&self,&cfg));
        cfg.mode = ENCODER_MODE_QUADRATURE;
        cfg.initial_hint = ENCODER_HINT_NONE;
        TEST_ASSERT_EQUAL_INT(ENCODER_TM4C123_ERROR_UNSUPPORTED, EncoderTm4c123_Init(&self,&cfg));
    }
    TEST_ASSERT_EQUAL_UINT32(0U,mock.count);
    TEST_ASSERT_EQUAL_UINT32(0U,mock.qei0.polls + mock.qei1.polls);
    TEST_ASSERT_EQUAL_UINT32(0U,mock.port_c.polls + mock.port_d.polls + mock.port_f.polls);
    TEST_ASSERT_EQUAL_INT(ENCODER_TM4C123_ERROR_NOT_INITIALIZED,EncoderTm4c123_Deinit(&self));
}
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(TestAllProfilesRejectedWithoutIo);
    return UNITY_END();
}
