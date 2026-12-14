#include "pwm_tm4c123_fixture.h"
#include <math.h>
#include <stddef.h>
void setUp(void) { PwmFixture_Setup(); }
void tearDown(void) { PwmFixture_Teardown(); }
static void TestPeriods(void) {
    const uint32_t invalid[]={0U,1U,2U,3U,5U,131069U,131071U,131072U,UINT32_MAX};
    for(size_t i=0U;i<sizeof invalid/sizeof invalid[0];i++){cfg.period_ticks=invalid[i]; STATUS(INVALID,PwmTm4c123_Init(&pwm,&cfg));}
    TEST_ASSERT_EQUAL_UINT64(0U,mock.count); TEST_ASSERT_EQUAL_UINT32(0U,mock.gpio_polls);
}
static void TestNullAndInvalidChannel(void) {
    float out=42.0F; PwmTm4c123Channel bad=PWM_TM4C123_CHANNEL_COUNT;
    STATUS(INVALID,PwmTm4c123_Init(NULL,&cfg)); STATUS(INVALID,PwmTm4c123_Init(&pwm,NULL));
    STATUS(INVALID,PwmTm4c123_SetDutyCycle(NULL,A,0.5F)); STATUS(INVALID,PwmTm4c123_GetDutyCycle(NULL,A,&out));
    STATUS(INVALID,PwmTm4c123_EnableChannel(NULL,A)); STATUS(INVALID,PwmTm4c123_DisableChannel(NULL,A)); STATUS(INVALID,PwmTm4c123_Deinit(NULL));
    STATUS(INVALID,PwmTm4c123_SetDutyCycle(&pwm,bad,0.5F)); STATUS(INVALID,PwmTm4c123_GetDutyCycle(&pwm,bad,&out));
    STATUS(INVALID,PwmTm4c123_EnableChannel(&pwm,bad)); STATUS(INVALID,PwmTm4c123_DisableChannel(&pwm,bad)); STATUS(INVALID,PwmTm4c123_GetDutyCycle(&pwm,A,NULL)); TEST_ASSERT_EQUAL_FLOAT(42.0F,out);
}
static void TestInvalidDuty(void) {
    PwmFixture_Init(25000U); STATUS(OK,PwmTm4c123_SetDutyCycle(&pwm,A,0.25F)); STATUS(OK,PwmTm4c123_EnableChannel(&pwm,A));
    const float invalid[]={-0.1F,1.1F,NAN,INFINITY,-INFINITY,nextafterf(0.0F,-1.0F),nextafterf(1.0F,2.0F)};
    size_t count=mock.count; uint32_t cmp=REG(PWM_O_1_CMPA);
    for(size_t i=0U;i<sizeof invalid/sizeof invalid[0];i++){STATUS(INVALID,PwmTm4c123_SetDutyCycle(&pwm,A,invalid[i]));}
    TEST_ASSERT_EQUAL_UINT64(count,mock.count); TEST_ASSERT_EQUAL_UINT32(cmp,REG(PWM_O_1_CMPA)); TEST_ASSERT_EQUAL_FLOAT(0.25F,pwm.duty_cycle[A]);
}
int main(void) { UNITY_BEGIN();
    RUN_TEST(TestPeriods);
    RUN_TEST(TestNullAndInvalidChannel);
    RUN_TEST(TestInvalidDuty);
    return UNITY_END();
}
