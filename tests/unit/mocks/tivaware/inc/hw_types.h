#ifndef LITTLEBOT_TEST_HW_TYPES_H
#define LITTLEBOT_TEST_HW_TYPES_H

#include <stdint.h>

#include "mock_hwreg.h"

#define HWREG(address) \
    (*MockHwreg_GetAddress((uint32_t)(address)))

#endif