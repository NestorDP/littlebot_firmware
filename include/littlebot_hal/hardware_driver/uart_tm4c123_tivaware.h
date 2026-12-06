/* Copyright (c) 2022-2025 Nestor D. Pereira Neto

 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:

 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.

 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#ifndef LITTLEBOT_HAL_HARDWARE_DRIVER_UART_TM4C123_TIVAWARE_H
#define LITTLEBOT_HAL_HARDWARE_DRIVER_UART_TM4C123_TIVAWARE_H

#include <stdint.h>

#include "littlebot_hal/interface/serial_port.h"

/**
 * @brief Configuration parameters for the TM4C123 UART backend.
 */
typedef struct {
    uint32_t baud_rate;

} UartTm4c123Config;

/**
 * @brief Instance context of the TM4C123 UART backend.
 *
 * Stores the configuration and internal state associated
 * with a concrete UART backend instance.
 */
typedef struct {
    UartTm4c123Config config;

} UartTm4c123Context;

/**
 * @brief Associates a SerialPort instance with the TM4C123
 *        TivaWare UART backend.
 *
 * This function prepares the software instance without
 * initializing the hardware peripheral.
 *
 * @param serial_port Pointer to the serial interface instance.
 * @param context Pointer to the UART backend context.
 * @param config Pointer to the UART configuration.
 *
 * @return Status of the backend creation operation.
 *
 * @pre The serial port must not be currently initialized.
 *
 * @note The serial port and context must remain valid
 *       throughout the lifetime of the backend.
 *
 * @note This initial implementation supports UART1 only.
 */
SerialPortStatus UartTm4c123_Create(
    SerialPort *serial_port, UartTm4c123Context *context, const UartTm4c123Config *config
);

#endif /* LITTLEBOT_HAL_HARDWARE_DRIVER_UART_TM4C123_TIVAWARE_H */
