/* Copyright (c) 2022-2026 Nestor D. Pereira Neto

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

#include "littlebot_hal/interface/serial_port.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Checks whether the operations table provides all required functions.
 *
 * @param[in] ops Pointer to the operations table.
 *
 * @return true if all required operations are available.
 * @return false otherwise.
 */
static bool SerialPort_HasValidOps(const SerialPortOps *ops) {
    if (ops == NULL) {
        return false;
    }

    if ((ops->initialize == NULL) || (ops->read == NULL) || (ops->write == NULL) ||
        (ops->deinitialize == NULL)) {
        return false;
    }

    return true;
}

SerialPortStatus SerialPort_Init(SerialPort *self) {
    SerialPortStatus status = SERIAL_PORT_ERROR_INVALID_ARGUMENT;

    if (self == NULL) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    if (SerialPort_HasValidOps(self->ops) == false) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    if (self->initialized == true) {
        return SERIAL_PORT_ERROR_ALREADY_INITIALIZED;
    }

    status = self->ops->initialize(self);

    if (status == SERIAL_PORT_OK) {
        self->initialized = true;
    }

    return status;
}

SerialPortStatus
SerialPort_Read(SerialPort *self, uint8_t *buffer, size_t capacity, size_t *bytes_read) {
    SerialPortStatus status = SERIAL_PORT_ERROR_INVALID_ARGUMENT;

    if (bytes_read == NULL) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    *bytes_read = 0U;

    if (self == NULL) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    if ((buffer == NULL) && (capacity > 0U)) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    if (SerialPort_HasValidOps(self->ops) == false) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    if (self->initialized == false) {
        return SERIAL_PORT_ERROR_NOT_INITIALIZED;
    }

    /* A zero-capacity read does not require a backend operation. */
    if (capacity == 0U) {
        return SERIAL_PORT_OK;
    }

    status = self->ops->read(self, buffer, capacity, bytes_read);

    /* Verify that the backend respected the buffer capacity. */
    if (*bytes_read > capacity) {
        *bytes_read = 0U;
        return SERIAL_PORT_ERROR_IO;
    }

    return status;
}

SerialPortStatus
SerialPort_Write(SerialPort *self, const uint8_t *buffer, size_t length, size_t *bytes_written) {
    SerialPortStatus status = SERIAL_PORT_ERROR_INVALID_ARGUMENT;

    if (bytes_written == NULL) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    *bytes_written = 0U;

    if (self == NULL) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    if ((buffer == NULL) && (length > 0U)) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    if (SerialPort_HasValidOps(self->ops) == false) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    if (self->initialized == false) {
        return SERIAL_PORT_ERROR_NOT_INITIALIZED;
    }

    /*
     * A zero-length write does not require a backend operation.
     */
    if (length == 0U) {
        return SERIAL_PORT_OK;
    }

    status = self->ops->write(self, buffer, length, bytes_written);

    /*
     * Verify that the backend did not report more bytes than requested.
     */
    if (*bytes_written > length) {
        *bytes_written = 0U;
        return SERIAL_PORT_ERROR_IO;
    }

    return status;
}

/* -------------------------------------------------------------------------- */

SerialPortStatus SerialPort_Deinit(SerialPort *self) {
    SerialPortStatus status = SERIAL_PORT_ERROR_INVALID_ARGUMENT;

    if (self == NULL) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    if (SerialPort_HasValidOps(self->ops) == false) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    if (self->initialized == false) {
        return SERIAL_PORT_ERROR_NOT_INITIALIZED;
    }

    status = self->ops->deinitialize(self);

    if (status == SERIAL_PORT_OK) {
        self->initialized = false;
    }

    return status;
}
