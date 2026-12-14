#include "mock_tivaware.h"
#include "driverlib/sysctl.h"
#include "unity.h"
void SysCtlPeripheralEnable(uint32_t peripheral) {
    TEST_ASSERT_TRUE(peripheral == SYSCTL_PERIPH_GPIOB || peripheral == SYSCTL_PERIPH_PWM0);
}
bool SysCtlPeripheralReady(uint32_t peripheral) {
    if (peripheral == SYSCTL_PERIPH_GPIOB) { mock.gpio_polls++; return mock.gpio_ready; }
    TEST_ASSERT_EQUAL_UINT32(SYSCTL_PERIPH_PWM0, peripheral);
    mock.pwm_polls++; return mock.pwm_ready;
}
void SysCtlPWMClockSet(uint32_t config) { mock.clock=config; }
