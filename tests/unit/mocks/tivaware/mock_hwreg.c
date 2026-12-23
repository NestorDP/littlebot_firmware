#include "mock_hwreg.h"

#include <stddef.h>

#include "unity.h"

#include "inc/hw_memmap.h"
#include "inc/hw_pwm.h"
#include "inc/hw_gpio.h"
#include "inc/hw_qei.h"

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
    {PWM0_BASE + PWM_O_1_DBCTL, 0U},
    {QEI0_BASE + QEI_O_CTL, 0U},
    {QEI1_BASE + QEI_O_CTL, 0U}
};

#define MOCK_REGISTER_COUNT \
    (sizeof(registers) / sizeof(registers[0]))

/*
 * HWREG is an lvalue, so the mock observes changed writes when the next
 * access occurs. Models the PD7 commit/relock sequence; same-value writes
 * cannot be detected by an lvalue substitute. Only PD7 is writable in CR.
 */
static volatile uint32_t gpio_d_lock = GPIO_LOCK_LOCKED;
static volatile uint32_t gpio_d_cr = UINT32_C(0x7f);
static uint32_t last_lock = GPIO_LOCK_LOCKED;
static uint32_t last_cr = UINT32_C(0x7f);

static void SyncProtection(void) {
    if (gpio_d_lock != last_lock) {
        last_lock = gpio_d_lock == GPIO_LOCK_KEY ? GPIO_LOCK_UNLOCKED : GPIO_LOCK_LOCKED;
        gpio_d_lock = last_lock;
    }
    if (gpio_d_cr != last_cr) {
        if (last_lock == GPIO_LOCK_UNLOCKED) {
            last_cr = UINT32_C(0x7f) | (gpio_d_cr & UINT32_C(0x80));
            last_lock = GPIO_LOCK_LOCKED;
            gpio_d_lock = last_lock;
        }
        gpio_d_cr = last_cr;
    }
}

void MockHwreg_Reset(void) {
    gpio_d_lock = last_lock = GPIO_LOCK_LOCKED;
    gpio_d_cr = last_cr = UINT32_C(0x7f);
    for (size_t i = 0U; i < MOCK_REGISTER_COUNT; i++) {
        registers[i].value = 0U;
    }
}

volatile uint32_t *MockHwreg_GetAddress(
    uint32_t address
) {
    SyncProtection();
    if (address == GPIO_PORTD_BASE + GPIO_O_LOCK) {
        return &gpio_d_lock;
    }
    if (address == GPIO_PORTD_BASE + GPIO_O_CR) {
        return &gpio_d_cr;
    }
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