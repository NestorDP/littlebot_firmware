#include "pwm_tm4c123_fixture.h"
#include <math.h>
#include <stddef.h>
void setUp(void) { PwmFixture_Setup(); }
void tearDown(void) { PwmFixture_Teardown(); }
static void TestInitialState(void) {
    PwmFixture_Init(25000U); cfg.period_ticks=4U;
    TEST_ASSERT_TRUE(pwm.initialized); TEST_ASSERT_EQUAL_UINT32(25000U,pwm.config.period_ticks);
    TEST_ASSERT_FALSE(pwm.channel_enabled[A]); TEST_ASSERT_FALSE(pwm.channel_enabled[B]);
    TEST_ASSERT_EQUAL_FLOAT(0.0F,pwm.duty_cycle[A]); TEST_ASSERT_EQUAL_FLOAT(0.0F,pwm.duty_cycle[B]);
    TEST_ASSERT_EQUAL_UINT32(0U,REG(PWM_O_ENABLE)&12U); TEST_ASSERT_EQUAL_UINT32(12500U,REG(PWM_O_1_LOAD));
}
static void TestOwnership(void) {
    PwmFixture_Init(25000U); size_t count=mock.count;
    STATUS(PWM_TM4C123_ERROR_ALREADY_INITIALIZED,PwmTm4c123_Init(&pwm,&cfg));
    STATUS(PWM_TM4C123_ERROR_BUSY,PwmTm4c123_Init(&other,&cfg));
    TEST_ASSERT_EQUAL_UINT64(count,mock.count); TEST_ASSERT_FALSE(other.initialized);
}
static void TestGpioTimeout(void) {
    mock.gpio_ready=false; STATUS(IO,PwmTm4c123_Init(&pwm,&cfg));
    TEST_ASSERT_FALSE(pwm.initialized); TEST_ASSERT_TRUE(mock.gpio_polls>0U && mock.gpio_polls<=100002U); TEST_ASSERT_EQUAL_UINT32(0U,mock.pwm_polls);
    mock.gpio_ready=true; STATUS(OK,PwmTm4c123_Init(&other,&cfg));
}
static void TestPwmTimeout(void) {
    mock.pwm_ready=false; STATUS(IO,PwmTm4c123_Init(&pwm,&cfg)); TEST_ASSERT_FALSE(pwm.initialized);
    TEST_ASSERT_TRUE(mock.pwm_polls>0U && mock.pwm_polls<=100002U); mock.pwm_ready=true; STATUS(OK,PwmTm4c123_Init(&other,&cfg));
}
static void TestPeriodMismatch(void) {
    mock.bad_period=true; STATUS(IO,PwmTm4c123_Init(&pwm,&cfg)); TEST_ASSERT_FALSE(pwm.initialized);
    TEST_ASSERT_EQUAL_UINT32(0U,REG(PWM_O_ENABLE)&12U); TEST_ASSERT_EQUAL_UINT32(0U,REG(PWM_O_1_CTL)&1U); TEST_ASSERT_EQUAL_UINT32(0U,mock.gpio_pwm&48U);
    mock.bad_period=false; STATUS(OK,PwmTm4c123_Init(&other,&cfg));
}
int main(void) { UNITY_BEGIN();
    RUN_TEST(TestInitialState);
    RUN_TEST(TestOwnership);
    RUN_TEST(TestGpioTimeout);
    RUN_TEST(TestPwmTimeout);
    RUN_TEST(TestPeriodMismatch);
    return UNITY_END();
}
