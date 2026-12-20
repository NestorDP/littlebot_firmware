#include "mock_tivaware.h"
#include "driverlib/sysctl.h"
#include "unity.h"

void SysCtlPeripheralEnable(uint32_t peripheral) {
    if (peripheral == SYSCTL_PERIPH_GPIOD) {
        mock.port_d.enables++;
    } else if (peripheral == SYSCTL_PERIPH_GPIOE) {
        mock.port_e.enables++;
    } else {
        TEST_ASSERT_TRUE(peripheral == SYSCTL_PERIPH_GPIOB || peripheral == SYSCTL_PERIPH_PWM0);
        /* Preserve the original PWM mock event sequence. */
        return;
    }
    MockTivaware_Record(MOCK_PERIPHERAL_ENABLE, peripheral, 0U);
}

bool SysCtlPeripheralReady(uint32_t peripheral) {
    if (peripheral == SYSCTL_PERIPH_GPIOB) {
        mock.gpio_polls++;
        return mock.gpio_ready;
    }
    if (peripheral == SYSCTL_PERIPH_PWM0) {
        mock.pwm_polls++;
        return mock.pwm_ready;
    }
    TEST_ASSERT_TRUE(peripheral == SYSCTL_PERIPH_GPIOD || peripheral == SYSCTL_PERIPH_GPIOE);
    MockGpioPort *port = peripheral == SYSCTL_PERIPH_GPIOD ? &mock.port_d : &mock.port_e;
    port->polls++;
    return port->ready && port->polls > port->ready_after;
}

void SysCtlPWMClockSet(uint32_t config) {
    mock.clock = config;
}
