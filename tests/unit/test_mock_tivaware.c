#include <stdint.h>

#include "unity.h"

#include "mock_hwreg.h"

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

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(TestRegisterInitialValue);
    RUN_TEST(TestRegisterWriteAndRead);
    RUN_TEST(TestHwregAssignment);
    RUN_TEST(TestRegisterIndependence);
    RUN_TEST(TestRegisterReadModifyWrite);
    RUN_TEST(TestRegisterReset);

    return UNITY_END();
}