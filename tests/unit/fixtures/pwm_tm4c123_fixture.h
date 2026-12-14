#ifndef LITTLEBOT_PWM_FIXTURE_H
#define LITTLEBOT_PWM_FIXTURE_H
#include "unity.h"
#include "littlebot_hal/hardware_driver/pwm_tm4c123_tivaware.h"
#include "mock_tivaware.h"
#include "mock_hwreg.h"
#include "inc/hw_memmap.h"
#include "inc/hw_pwm.h"
#define A PWM_TM4C123_CHANNEL_2
#define B PWM_TM4C123_CHANNEL_3
#define OK PWM_TM4C123_OK
#define INVALID PWM_TM4C123_ERROR_INVALID_ARGUMENT
#define IO PWM_TM4C123_ERROR_IO
#define REG(o) MockHwreg_Read(PWM0_BASE+(o))
#define STATUS(expected,call) TEST_ASSERT_EQUAL_INT(expected,call)
extern PwmTm4c123 pwm, other;
extern PwmTm4c123Config cfg;
void PwmFixture_Setup(void);
void PwmFixture_Teardown(void);
void PwmFixture_Init(uint32_t period);
#endif
