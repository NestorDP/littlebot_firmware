#ifndef LITTLEBOT_TEST_MOCK_HWREG_H
#define LITTLEBOT_TEST_MOCK_HWREG_H

#include <stdint.h>

void MockHwreg_Reset(void);

volatile uint32_t *MockHwreg_GetAddress(
    uint32_t address
);

uint32_t MockHwreg_Read(uint32_t address);

void MockHwreg_Write(
    uint32_t address,
    uint32_t value
);

#endif