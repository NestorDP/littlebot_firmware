#include "pwm_tm4c123_fixture.h"
#include <math.h>
#include <stddef.h>
void setUp(void) { PwmFixture_Setup(); }
void tearDown(void) { PwmFixture_Teardown(); }
static void TestShutdownClearsState(void) {
    PwmFixture_Init(25000U); STATUS(OK,PwmTm4c123_SetDutyCycle(&pwm,A,1.0F)); STATUS(OK,PwmTm4c123_EnableChannel(&pwm,A)); STATUS(OK,PwmTm4c123_Deinit(&pwm));
    TEST_ASSERT_FALSE(pwm.initialized); TEST_ASSERT_FALSE(pwm.channel_enabled[A]); TEST_ASSERT_FALSE(pwm.channel_enabled[B]); TEST_ASSERT_EQUAL_FLOAT(0.0F,pwm.duty_cycle[A]); TEST_ASSERT_EQUAL_FLOAT(0.0F,pwm.duty_cycle[B]); TEST_ASSERT_EQUAL_UINT32(0U,pwm.config.period_ticks); TEST_ASSERT_EQUAL_UINT32(0U,REG(PWM_O_ENABLE)&12U); TEST_ASSERT_EQUAL_UINT32(0U,REG(PWM_O_1_CTL)&1U);
}
static void TestShutdownFailureRetainsOwner(void) {
    PwmFixture_Init(25000U); STATUS(OK,PwmTm4c123_SetDutyCycle(&pwm,A,0.5F)); STATUS(OK,PwmTm4c123_EnableChannel(&pwm,A)); size_t count=mock.count;
    mock.pwm_ready=false; STATUS(IO,PwmTm4c123_Deinit(&pwm)); mock.pwm_ready=true; mock.gpio_ready=false; STATUS(IO,PwmTm4c123_Deinit(&pwm));
    TEST_ASSERT_TRUE(pwm.initialized); TEST_ASSERT_TRUE(pwm.channel_enabled[A]); TEST_ASSERT_EQUAL_FLOAT(0.5F,pwm.duty_cycle[A]); TEST_ASSERT_EQUAL_UINT64(count,mock.count); STATUS(PWM_TM4C123_ERROR_BUSY,PwmTm4c123_Init(&other,&cfg));
    mock.gpio_ready=true; STATUS(OK,PwmTm4c123_Deinit(&pwm)); STATUS(OK,PwmTm4c123_Init(&other,&cfg));
}
int main(void) { UNITY_BEGIN();
    RUN_TEST(TestShutdownClearsState);
    RUN_TEST(TestShutdownFailureRetainsOwner);
    return UNITY_END();
}
