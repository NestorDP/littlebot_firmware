#include "pwm_tm4c123_fixture.h"
#include <math.h>
#include <stddef.h>
void setUp(void) { PwmFixture_Setup(); }
void tearDown(void) { PwmFixture_Teardown(); }
static void TestUninitialized(void) {
    float out=42.0F;
    STATUS(PWM_TM4C123_ERROR_NOT_INITIALIZED,PwmTm4c123_GetDutyCycle(&pwm,A,&out)); TEST_ASSERT_EQUAL_FLOAT(42.0F,out);
    STATUS(PWM_TM4C123_ERROR_NOT_INITIALIZED,PwmTm4c123_SetDutyCycle(&pwm,A,0.5F)); STATUS(PWM_TM4C123_ERROR_NOT_INITIALIZED,PwmTm4c123_EnableChannel(&pwm,A)); STATUS(PWM_TM4C123_ERROR_NOT_INITIALIZED,PwmTm4c123_DisableChannel(&pwm,A)); STATUS(PWM_TM4C123_ERROR_NOT_INITIALIZED,PwmTm4c123_Deinit(&pwm)); TEST_ASSERT_EQUAL_UINT64(0U,mock.count);
}
static void TestIdempotenceAndReuse(void) {
    PwmFixture_Init(25000U); STATUS(OK,PwmTm4c123_EnableChannel(&pwm,A)); size_t count=mock.count;
    STATUS(OK,PwmTm4c123_EnableChannel(&pwm,A)); TEST_ASSERT_EQUAL_UINT64(count,mock.count);
    STATUS(OK,PwmTm4c123_DisableChannel(&pwm,A)); count=mock.count; STATUS(OK,PwmTm4c123_DisableChannel(&pwm,A)); TEST_ASSERT_EQUAL_UINT64(count,mock.count);
    STATUS(OK,PwmTm4c123_Deinit(&pwm)); STATUS(OK,PwmTm4c123_Init(&other,&cfg)); STATUS(OK,PwmTm4c123_Deinit(&other)); STATUS(OK,PwmTm4c123_Init(&pwm,&cfg));
}
int main(void) { UNITY_BEGIN();
    RUN_TEST(TestUninitialized);
    RUN_TEST(TestIdempotenceAndReuse);
    return UNITY_END();
}
