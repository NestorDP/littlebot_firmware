#include "pwm_tm4c123_fixture.h"
#include <math.h>
#include <stddef.h>
void setUp(void) { PwmFixture_Setup(); }
void tearDown(void) { PwmFixture_Teardown(); }
static void TestUnrelatedBits(void) {
    MockHwreg_Write(PWM0_BASE+PWM_O_ENABLE,0x81U); MockHwreg_Write(PWM0_BASE+PWM_O_INVERT,0xFFU); MockHwreg_Write(PWM0_BASE+PWM_O_FAULTVAL,0xFFU); MockHwreg_Write(PWM0_BASE+PWM_O_ENUPD,0xFFFFU); mock.gpio_value=0x81U; mock.gpio_pwm=0x81U;
    PwmFixture_Init(25000U); TEST_ASSERT_EQUAL_HEX32(0xFF0FU,REG(PWM_O_ENUPD)); TEST_ASSERT_EQUAL_HEX32(0xF3U,REG(PWM_O_INVERT)); TEST_ASSERT_EQUAL_HEX32(0xF3U,REG(PWM_O_FAULTVAL));
    STATUS(OK,PwmTm4c123_SetDutyCycle(&pwm,A,0.5F)); STATUS(OK,PwmTm4c123_EnableChannel(&pwm,A)); STATUS(OK,PwmTm4c123_Deinit(&pwm));
    TEST_ASSERT_EQUAL_HEX32(0x81U,REG(PWM_O_ENABLE)); TEST_ASSERT_EQUAL_HEX32(0x81U,mock.gpio_value); TEST_ASSERT_EQUAL_HEX32(0x81U,mock.gpio_pwm);
}
int main(void) { UNITY_BEGIN();
    RUN_TEST(TestUnrelatedBits);
    return UNITY_END();
}
