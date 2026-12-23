#ifndef LITTLEBOT_HAL_HARDWARE_DRIVER_MOTOR_TM4C123_ADAPTER_H
#define LITTLEBOT_HAL_HARDWARE_DRIVER_MOTOR_TM4C123_ADAPTER_H

#include "littlebot_hal/hardware_driver/motor_tm4c123_tivaware.h"
#include "littlebot_hal/interface/motor_driver.h"

/**
 * @brief Bind a typed initialized Motor to the portable view.
 * @pre Root keeps backend initialized and at a stable address while bound.
 * @note Root must unbind after quiescing users and before backend Deinit.
 */
MotorDriverStatus MotorTm4c123_BindDriver(MotorTm4c123 *self, MotorDriver *driver);

#endif /* LITTLEBOT_HAL_HARDWARE_DRIVER_MOTOR_TM4C123_ADAPTER_H */
