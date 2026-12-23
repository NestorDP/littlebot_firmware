#include "mock_tivaware.h"
#include "driverlib/sysctl.h"
#include "inc/hw_memmap.h"
#include "unity.h"

static MockGpioPort *PortForPeripheral(uint32_t peripheral) {
    switch (peripheral) {
        case SYSCTL_PERIPH_GPIOC: return &mock.port_c;
        case SYSCTL_PERIPH_GPIOD: return &mock.port_d;
        case SYSCTL_PERIPH_GPIOE: return &mock.port_e;
        case SYSCTL_PERIPH_GPIOF: return &mock.port_f;
        default: TEST_FAIL_MESSAGE("Unsupported peripheral"); return NULL;
    }
}
static bool IsQei(uint32_t peripheral) {
    return peripheral == SYSCTL_PERIPH_QEI0 || peripheral == SYSCTL_PERIPH_QEI1;
}
static uint32_t QeiBase(uint32_t peripheral) {
    return peripheral == SYSCTL_PERIPH_QEI0 ? QEI0_BASE : QEI1_BASE;
}

void SysCtlPeripheralEnable(uint32_t peripheral) {
    if (peripheral == SYSCTL_PERIPH_GPIOB || peripheral == SYSCTL_PERIPH_PWM0) {
        /* Preserve legacy PWM mock event sequence. */
        return;
    }
    if (IsQei(peripheral)) {
        MockTivaware_Qei(QeiBase(peripheral))->enables++;
    } else {
        PortForPeripheral(peripheral)->enables++;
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
    if (IsQei(peripheral)) {
        MockQei *qei = MockTivaware_Qei(QeiBase(peripheral));
        qei->polls++;
        return qei->ready && qei->polls > qei->ready_after;
    }
    MockGpioPort *port = PortForPeripheral(peripheral);
    port->polls++;
    return port->ready && port->polls > port->ready_after;
}

void SysCtlPeripheralReset(uint32_t peripheral) {
    TEST_ASSERT_TRUE(IsQei(peripheral));
    MockQei_ResetPeripheral(QeiBase(peripheral));
}

void SysCtlPWMClockSet(uint32_t config) {
    mock.clock = config;
}
