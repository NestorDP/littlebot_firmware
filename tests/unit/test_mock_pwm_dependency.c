#include "unity.h"
#include "mock_pwm_dependency.h"

static PwmTm4c123 pwm;

void setUp(void) {
    MockTivaware_Reset();
    MockPwmDependency_Reset(&pwm);
}

void tearDown(void) {
}

static void TestChannelIndependenceAndFailure(void) {
    const PwmTm4c123Channel a = PWM_TM4C123_CHANNEL_2;
    const PwmTm4c123Channel b = PWM_TM4C123_CHANNEL_3;
    float duty = -1.0F;
    TEST_ASSERT_EQUAL_INT(PWM_TM4C123_OK, PwmTm4c123_SetDutyCycle(&pwm, a, 0.25F));
    TEST_ASSERT_EQUAL_INT(PWM_TM4C123_OK, PwmTm4c123_EnableChannel(&pwm, a));
    MockPwmDependency_Fail((MockPwmFailure){MOCK_PWM_SET, PWM_TM4C123_ERROR_IO, 1U, 2U});
    TEST_ASSERT_EQUAL_INT(PWM_TM4C123_OK, PwmTm4c123_SetDutyCycle(&pwm, b, 0.5F));
    for (unsigned int i = 0U; i < 2U; ++i) {
        TEST_ASSERT_EQUAL_INT(PWM_TM4C123_ERROR_IO, PwmTm4c123_SetDutyCycle(&pwm, b, 1.0F));
        TEST_ASSERT_TRUE(pwm.duty_cycle[b] == 0.5F);
    }
    TEST_ASSERT_EQUAL_INT(PWM_TM4C123_OK, PwmTm4c123_SetDutyCycle(&pwm, b, 1.0F));
    TEST_ASSERT_EQUAL_INT(PWM_TM4C123_OK, PwmTm4c123_GetDutyCycle(&pwm, a, &duty));
    TEST_ASSERT_TRUE(duty == 0.25F);
    TEST_ASSERT_TRUE(pwm.channel_enabled[a]);
    TEST_ASSERT_FALSE(pwm.channel_enabled[b]);
    TEST_ASSERT_EQUAL_INT(MOCK_PWM_GET, mock.log[mock.count - 1U].event);
}

static void TestInvalidAndUnowned(void) {
    float duty = -1.0F;
    const PwmTm4c123 other = {0};
    TEST_ASSERT_EQUAL_INT(PWM_TM4C123_ERROR_NOT_INITIALIZED,
                          PwmTm4c123_GetDutyCycle(&other, PWM_TM4C123_CHANNEL_2, &duty));
    TEST_ASSERT_EQUAL_INT(PWM_TM4C123_ERROR_INVALID_ARGUMENT,
                          PwmTm4c123_SetDutyCycle(&pwm, PWM_TM4C123_CHANNEL_COUNT, 0.5F));
    TEST_ASSERT_TRUE(duty == -1.0F);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(TestChannelIndependenceAndFailure);
    RUN_TEST(TestInvalidAndUnowned);
    return UNITY_END();
}
