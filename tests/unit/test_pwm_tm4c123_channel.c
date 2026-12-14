#include "pwm_tm4c123_fixture.h"
#include <math.h>
#include <stddef.h>
void setUp(void) { PwmFixture_Setup(); }
void tearDown(void) { PwmFixture_Teardown(); }
static void TestIndependentChannels(void) {
    PwmFixture_Init(25000U); size_t count=mock.count;
    STATUS(OK,PwmTm4c123_SetDutyCycle(&pwm,A,0.25F)); TEST_ASSERT_EQUAL_UINT64(count,mock.count);
    STATUS(OK,PwmTm4c123_EnableChannel(&pwm,A)); STATUS(OK,PwmTm4c123_SetDutyCycle(&pwm,B,0.75F)); STATUS(OK,PwmTm4c123_EnableChannel(&pwm,B));
    TEST_ASSERT_EQUAL_UINT32(9375U,REG(PWM_O_1_CMPA)); TEST_ASSERT_EQUAL_UINT32(3125U,REG(PWM_O_1_CMPB));
    STATUS(OK,PwmTm4c123_SetDutyCycle(&pwm,A,0.5F)); TEST_ASSERT_EQUAL_UINT32(3125U,REG(PWM_O_1_CMPB));
    STATUS(OK,PwmTm4c123_DisableChannel(&pwm,A)); TEST_ASSERT_EQUAL_UINT32(8U,REG(PWM_O_ENABLE)&12U);
    float out=0.0F; STATUS(OK,PwmTm4c123_GetDutyCycle(&pwm,A,&out)); TEST_ASSERT_EQUAL_FLOAT(0.5F,out);
    STATUS(OK,PwmTm4c123_EnableChannel(&pwm,A)); TEST_ASSERT_EQUAL_UINT32(6250U,REG(PWM_O_1_CMPA));
    STATUS(OK,PwmTm4c123_SetDutyCycle(&pwm,B,0.25F)); TEST_ASSERT_EQUAL_UINT32(6250U,REG(PWM_O_1_CMPA)); TEST_ASSERT_EQUAL_UINT32(12500U,REG(PWM_O_1_LOAD));
}
int main(void) { UNITY_BEGIN();
    RUN_TEST(TestIndependentChannels);
    return UNITY_END();
}
