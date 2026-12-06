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

#include "littlebot_hal/hardware_driver/uart_tm4c123_tivaware.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "littlebot_hal/interface/serial_port.h"

/* TivaWare dependencies */
#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"
#include "driverlib/sysctl.h"
#include "driverlib/uart.h"
#include "inc/hw_memmap.h"

/* Private hardware configuration */

#define UART_BACKEND_BASE UART1_BASE
#define UART_BACKEND_PERIPHERAL SYSCTL_PERIPH_UART1

#define UART_BACKEND_GPIO_BASE GPIO_PORTB_BASE
#define UART_BACKEND_GPIO_PERIPH SYSCTL_PERIPH_GPIOB

#define UART_BACKEND_RX_PIN GPIO_PIN_0
#define UART_BACKEND_TX_PIN GPIO_PIN_1

#define UART_BACKEND_RX_PIN_CONFIG GPIO_PB0_U1RX
#define UART_BACKEND_TX_PIN_CONFIG GPIO_PB1_U1TX

enum {
    UART_BACKEND_CLOCK_HZ = 16000000U,
    UART_BACKEND_READY_LIMIT = 100000U
};

/* Private operation declarations */

static SerialPortStatus Uart_Initialize(SerialPort *self);

static SerialPortStatus
Uart_Read(SerialPort *self, uint8_t *buffer, size_t capacity, size_t *bytes_read);

static SerialPortStatus
Uart_Write(SerialPort *self, const uint8_t *buffer, size_t length, size_t *bytes_written);

static SerialPortStatus Uart_Deinitialize(SerialPort *self);

/* Private helper declarations */

static bool Uart_WaitPeripheralReady(uint32_t peripheral);

/* Backend operations table */

static const SerialPortOps uart_ops = {
    .initialize = Uart_Initialize,
    .read = Uart_Read,
    .write = Uart_Write,
    .deinitialize = Uart_Deinitialize
};

/* Public functions */

SerialPortStatus UartTm4c123_Create(
    SerialPort *serial_port, UartTm4c123Context *context, const UartTm4c123Config *config
) {
    if ((serial_port == NULL) || (context == NULL) || (config == NULL)) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    if (config->baud_rate == 0U) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    /* Initialize the backend context. */
    context->config = *config;

    /* Associate the interface with the backend. */
    serial_port->ops = &uart_ops;
    serial_port->context = context;
    serial_port->initialized = false;

    return SERIAL_PORT_OK;
}

/* Private functions */

static bool Uart_WaitPeripheralReady(uint32_t peripheral) {
    uint32_t count = 0U;

    while (!SysCtlPeripheralReady(peripheral)) {
        count++;

        if (count >= UART_BACKEND_READY_LIMIT) {
            return false;
        }
    }

    return true;
}

static SerialPortStatus Uart_Initialize(SerialPort *self) {
    const UartTm4c123Context *context = NULL;

    if ((self == NULL) || (self->context == NULL)) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    context = (const UartTm4c123Context *)self->context;

    /* Enable GPIO and UART peripherals. */
    SysCtlPeripheralEnable(UART_BACKEND_GPIO_PERIPH);
    SysCtlPeripheralEnable(UART_BACKEND_PERIPHERAL);

    /* Wait until the peripherals are ready. */
    if (!Uart_WaitPeripheralReady(UART_BACKEND_GPIO_PERIPH)) {
        return SERIAL_PORT_ERROR_IO;
    }

    if (!Uart_WaitPeripheralReady(UART_BACKEND_PERIPHERAL)) {
        return SERIAL_PORT_ERROR_IO;
    }

    UARTDisable(UART_BACKEND_BASE);

    /* Configure the UART pin multiplexing. */
    GPIOPinConfigure(UART_BACKEND_RX_PIN_CONFIG);
    GPIOPinConfigure(UART_BACKEND_TX_PIN_CONFIG);

    GPIOPinTypeUART(UART_BACKEND_GPIO_BASE, UART_BACKEND_RX_PIN | UART_BACKEND_TX_PIN);

    /* Select the 16 MHz internal oscillator. */
    UARTClockSourceSet(UART_BACKEND_BASE, UART_CLOCK_PIOSC);

    /* Configure baud rate and data format: 8N1. */
    UARTConfigSetExpClk(
        UART_BACKEND_BASE,
        UART_BACKEND_CLOCK_HZ,
        context->config.baud_rate,
        /* Retain zero-valued flags to explicitly describe the 8N1 format. */
        /* NOLINTNEXTLINE(misc-redundant-expression) */
        UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE
    );

    UARTFIFOEnable(UART_BACKEND_BASE);

    UARTEnable(UART_BACKEND_BASE);

    return SERIAL_PORT_OK;
}

static SerialPortStatus
Uart_Read(SerialPort *self, uint8_t *buffer, size_t capacity, size_t *bytes_read) {
    size_t index = 0U;
    int32_t received_byte = 0;

    if (bytes_read == NULL) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    *bytes_read = 0U;

    if ((self == NULL) || (self->context == NULL) || ((buffer == NULL) && (capacity > 0U))) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    while (index < capacity) {
        received_byte = UARTCharGetNonBlocking(UART_BACKEND_BASE);

        if (received_byte < 0) {
            break;
        }

        buffer[index] = (uint8_t)received_byte;
        index++;
    }

    *bytes_read = index;

    return SERIAL_PORT_OK;
}

static SerialPortStatus
Uart_Write(SerialPort *self, const uint8_t *buffer, size_t length, size_t *bytes_written) {
    size_t index = 0U;

    if (bytes_written == NULL) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    *bytes_written = 0U;

    if ((self == NULL) || (self->context == NULL) || ((buffer == NULL) && (length > 0U))) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    while (index < length) {
        if (!UARTCharPutNonBlocking(UART_BACKEND_BASE, buffer[index])) {
            break;
        }

        index++;
    }

    *bytes_written = index;

    return SERIAL_PORT_OK;
}

static SerialPortStatus Uart_Deinitialize(SerialPort *self) {
    if ((self == NULL) || (self->context == NULL)) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    /*
     * Do not disable the peripheral while transmission
     * is still in progress.
     */
    if (UARTBusy(UART_BACKEND_BASE)) {
        return SERIAL_PORT_ERROR_IO;
    }

    UARTDisable(UART_BACKEND_BASE);

    return SERIAL_PORT_OK;
}
