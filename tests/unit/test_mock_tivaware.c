#include <stdint.h>

#include "unity.h"

#include "mock_hwreg.h"
#include "mock_tivaware.h"
#include "driverlib/gpio.h"
#include "driverlib/sysctl.h"

#include "inc/hw_memmap.h"
#include "inc/hw_pwm.h"
#include "inc/hw_types.h"

void setUp(void) {
    MockHwreg_Reset();
}

void tearDown(void) {
}

static void TestRegisterInitialValue(void) {
    TEST_ASSERT_EQUAL_HEX32(
        0U,
        MockHwreg_Read(PWM0_BASE + PWM_O_1_CTL)
    );
}

static void TestRegisterWriteAndRead(void) {
    const uint32_t address =
        PWM0_BASE + PWM_O_1_CTL;

    MockHwreg_Write(address, 0x12345678U);

    TEST_ASSERT_EQUAL_HEX32(
        0x12345678U,
        MockHwreg_Read(address)
    );
}

static void TestHwregAssignment(void) {
    const uint32_t address =
        PWM0_BASE + PWM_O_1_GENA;

    HWREG(address) = 0x000002C0U;

    TEST_ASSERT_EQUAL_HEX32(
        0x000002C0U,
        MockHwreg_Read(address)
    );
}

static void TestRegisterIndependence(void) {
    MockHwreg_Write(
        PWM0_BASE + PWM_O_1_CMPA,
        100U
    );

    MockHwreg_Write(
        PWM0_BASE + PWM_O_1_CMPB,
        200U
    );

    TEST_ASSERT_EQUAL_UINT32(
        100U,
        MockHwreg_Read(PWM0_BASE + PWM_O_1_CMPA)
    );

    TEST_ASSERT_EQUAL_UINT32(
        200U,
        MockHwreg_Read(PWM0_BASE + PWM_O_1_CMPB)
    );
}

static void TestRegisterReadModifyWrite(void) {
    const uint32_t address =
        PWM0_BASE + PWM_O_ENABLE;

    HWREG(address) = 0x01U;
    HWREG(address) |= 0x04U;

    TEST_ASSERT_EQUAL_HEX32(0x05U, HWREG(address));

    HWREG(address) &= ~((uint32_t)0x04U);

    TEST_ASSERT_EQUAL_HEX32(0x01U, HWREG(address));
}

static void TestRegisterReset(void) {
    const uint32_t address =
        PWM0_BASE + PWM_O_1_LOAD;

    MockHwreg_Write(address, 12500U);

    MockHwreg_Reset();

    TEST_ASSERT_EQUAL_UINT32(
        0U,
        MockHwreg_Read(address)
    );
}

static void TestDirectionPorts(void) {
    MockTivaware_Reset();
    mock.port_d.value = GPIO_PIN_1;
    mock.port_e.value = GPIO_PIN_0;
    mock.port_d.pwm = GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4;
    GPIOPinWrite(GPIO_PORTD_BASE, GPIO_PIN_2 | GPIO_PIN_3, GPIO_PIN_2);
    GPIOPinTypeGPIOOutput(GPIO_PORTD_BASE, GPIO_PIN_2 | GPIO_PIN_3);
    GPIOPinWrite(GPIO_PORTE_BASE, GPIO_PIN_2 | GPIO_PIN_3, GPIO_PIN_3);
    TEST_ASSERT_EQUAL_HEX32(GPIO_PIN_1 | GPIO_PIN_2, mock.port_d.value);
    TEST_ASSERT_EQUAL_HEX32(GPIO_PIN_0 | GPIO_PIN_3, mock.port_e.value);
    TEST_ASSERT_EQUAL_HEX32(GPIO_PIN_2 | GPIO_PIN_3, mock.port_d.output);
    TEST_ASSERT_EQUAL_HEX32(GPIO_PIN_4, mock.port_d.pwm);
    TEST_ASSERT_EQUAL_HEX32(0U, mock.port_e.output);
    TEST_ASSERT_EQUAL_HEX32(GPIO_PORTD_BASE, mock.log[0].base);
    TEST_ASSERT_EQUAL_HEX32(GPIO_PORTE_BASE, mock.log[2].base);
    mock.port_d.ready_after = 1U;
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOD);
    TEST_ASSERT_FALSE(SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOD));
    TEST_ASSERT_TRUE(SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOD));
    TEST_ASSERT_TRUE(SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOE));
    TEST_ASSERT_EQUAL_UINT32(2U, mock.port_d.polls);
    TEST_ASSERT_EQUAL_UINT32(1U, mock.port_e.polls);
    TEST_ASSERT_EQUAL_UINT32(1U, mock.port_d.enables);
    TEST_ASSERT_EQUAL_UINT32(0U, mock.port_e.enables);
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(TestRegisterInitialValue);
    RUN_TEST(TestRegisterWriteAndRead);
    RUN_TEST(TestHwregAssignment);
    RUN_TEST(TestRegisterIndependence);
    RUN_TEST(TestRegisterReadModifyWrite);
    RUN_TEST(TestRegisterReset);
    RUN_TEST(TestDirectionPorts);

    return UNITY_END();
}
