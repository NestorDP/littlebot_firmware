#include "mock_hwreg.h"

#include <stddef.h>

#include "unity.h"

#include "inc/hw_memmap.h"
#include "inc/hw_pwm.h"

typedef struct {
    uint32_t address;
    volatile uint32_t value;
} MockRegister;

static MockRegister registers[] = {
    {PWM0_BASE + PWM_O_CTL, 0U},
    {PWM0_BASE + PWM_O_ENABLE, 0U},
    {PWM0_BASE + PWM_O_INVERT, 0U},
    {PWM0_BASE + PWM_O_FAULTVAL, 0U},
    {PWM0_BASE + PWM_O_ENUPD, 0U},

    {PWM0_BASE + PWM_O_1_CTL, 0U},
    {PWM0_BASE + PWM_O_1_LOAD, 0U},
    {PWM0_BASE + PWM_O_1_CMPA, 0U},
    {PWM0_BASE + PWM_O_1_CMPB, 0U},
    {PWM0_BASE + PWM_O_1_GENA, 0U},
    {PWM0_BASE + PWM_O_1_GENB, 0U},
    {PWM0_BASE + PWM_O_1_DBCTL, 0U}
};

#define MOCK_REGISTER_COUNT \
    (sizeof(registers) / sizeof(registers[0]))

void MockHwreg_Reset(void) {
    for (size_t i = 0U; i < MOCK_REGISTER_COUNT; i++) {
        registers[i].value = 0U;
    }
}

volatile uint32_t *MockHwreg_GetAddress(
    uint32_t address
) {
    volatile uint32_t *result = NULL;

    for (size_t i = 0U; i < MOCK_REGISTER_COUNT; i++) {
        if (registers[i].address == address) {
            result = &registers[i].value;
            break;
        }
    }

    TEST_ASSERT_NOT_NULL_MESSAGE(
        result,
        "Unsupported hardware register address"
    );

    return result;
}

uint32_t MockHwreg_Read(uint32_t address) {
    return *MockHwreg_GetAddress(address);
}

void MockHwreg_Write(
    uint32_t address,
    uint32_t value
) {
    *MockHwreg_GetAddress(address) = value;
}