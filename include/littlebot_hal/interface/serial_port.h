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

#ifndef LITTLEBOT_HAL_INTERFACE_SERIAL_PORT_H
#define LITTLEBOT_HAL_INTERFACE_SERIAL_PORT_H

/**
 * @file serial_port.h
 * @brief Generic hardware-independent serial port interface.
 *
 * @details
 * Defines a generic serial port abstraction based on an operations table.
 * Concrete hardware backends provide the operations required to initialize,
 * read from, write to, and deinitialize a serial port.
 *
 * @date 2026
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Serial port instance declaration.
 *
 * @details
 * Forward declaration allowing the operations table to reference a serial
 * port instance before its complete definition.
 */
typedef struct SerialPortClass SerialPort;

/**
 * @brief Serial port operation status codes.
 */
typedef enum {
    SERIAL_PORT_OK = 0,                    /**< Operation completed successfully. */
    SERIAL_PORT_ERROR_INVALID_ARGUMENT,    /**< One or more arguments are invalid. */
    SERIAL_PORT_ERROR_NOT_INITIALIZED,     /**< Serial port instance is not initialized. */
    SERIAL_PORT_ERROR_ALREADY_INITIALIZED, /**< Serial port instance is already initialized. */
    SERIAL_PORT_ERROR_IO,                  /**< Hardware or communication error occurred. */
    SERIAL_PORT_ERROR_BUSY                 /**< Serial port is busy and cannot accept new operations. */
} SerialPortStatus;

/**
 * @brief Serial port operations provided by a concrete backend.
 *
 * @details
 * Defines the function pointers required to implement the generic serial
 * port interface. A concrete backend provides an operations table containing
 * its implementation of each operation.
 *
 * @see SerialPort
 */
typedef struct {
    /**
   * @brief Initializes the concrete serial port backend.
   */
    SerialPortStatus (*initialize)(SerialPort *self);

    /**
   * @brief Reads currently available bytes from the serial port.
   */
    SerialPortStatus (*read)(
        SerialPort *self, uint8_t *buffer, size_t capacity, size_t *bytes_read
    );

    /**
   * @brief Writes raw bytes to the serial port.
   */
    SerialPortStatus (*write)(
        SerialPort *self, const uint8_t *buffer, size_t length, size_t *bytes_written
    );

    /**
   * @brief Deinitializes the concrete serial port backend.
   */
    SerialPortStatus (*deinitialize)(SerialPort *self);

} SerialPortOps;

/**
 * @brief Generic serial port instance.
 *
 * @details
 * Represents a serial port independently of its underlying hardware.
 * The instance associates a concrete backend operations table with
 * backend-specific context data.
 */
struct SerialPortClass {
    const SerialPortOps *ops; /**< Pointer to the concrete backend operations table. */
    void *context;            /**< Pointer to backend-specific instance data. */
    bool initialized;         /**< Indicates whether the instance is initialized. */
};

/**
 * @brief Initializes a serial port instance.
 *
 * @details
 * Dispatches the initialization operation to the concrete backend
 * associated with the instance.
 *
 * @param[in,out] self Pointer to the serial port instance.
 *
 * @return SERIAL_PORT_OK if initialization succeeds.
 * @return SERIAL_PORT_ERROR_INVALID_ARGUMENT if the instance or its
 *         required operations are invalid.
 * @return SERIAL_PORT_ERROR_ALREADY_INITIALIZED if the instance is
 *         already initialized.
 * @return SERIAL_PORT_ERROR_IO if backend initialization fails.
 *
 * @pre The instance must have a valid operations table.
 *
 * @post The initialized state is set according to the initialization result.
 */
SerialPortStatus SerialPort_Init(SerialPort *self);

/**
 * @brief Reads available bytes from the serial port.
 *
 * Performs a nonblocking read of the raw byte stream.
 * Partial transfers are permitted.
 *
 * @param[in,out] self Pointer to the serial port instance.
 * @param[out] buffer Destination buffer.
 * @param[in] capacity Maximum number of bytes to read.
 * @param[out] bytes_read Number of bytes successfully read.
 *
 * @pre The serial port instance shall be initialized.
 * @pre bytes_read shall not be NULL.
 * @pre buffer shall not be NULL when capacity is nonzero.
 *
 * @post The number of bytes read shall not exceed capacity.
 * @post The serial port initialization state remains unchanged.
 * @post No bytes outside the destination buffer are modified.
 *
 * @retval SERIAL_PORT_OK Operation completed successfully,
 *         including partial and zero-byte transfers.
 * @retval SERIAL_PORT_ERROR_INVALID_ARGUMENT Invalid argument
 *         or interface configuration.
 * @retval SERIAL_PORT_ERROR_NOT_INITIALIZED Serial port is
 *         not initialized.
 * @retval SERIAL_PORT_ERROR_IO Backend communication failure.
 *
 * @note An empty receive buffer is not an error.
 * @note The caller retains ownership of the destination buffer.
 *
 * @warning Concurrent access shall be serialized by the caller.
 */
SerialPortStatus
SerialPort_Read(SerialPort *self, uint8_t *buffer, size_t capacity, size_t *bytes_read);

/**
 * @brief Writes raw bytes to a serial port instance.
 *
 * @details
 * Dispatches the write operation to the concrete backend.
 * No framing, delimiters, or null terminators are added.
 *
 * @param[in,out] self Pointer to the serial port instance.
 * @param[in] buffer Source buffer containing the bytes to transmit.
 * @param[in] length Number of bytes to transmit.
 * @param[out] bytes_written bytes_written Number of bytes accepted by the
 *                           backend for transmission.
 *
 * @return SERIAL_PORT_OK if the write operation succeeds.
 * @return SERIAL_PORT_ERROR_INVALID_ARGUMENT if an argument is invalid.
 * @return SERIAL_PORT_ERROR_NOT_INITIALIZED if the instance is not initialized.
 * @return SERIAL_PORT_ERROR_IO if a hardware or communication error occurs.
 *
 * @pre The instance must be initialized.
 * @pre buffer must be valid when length is nonzero.
 * @pre bytes_written must be a valid pointer.
 *
 * @post bytes_written contains the number of bytes transmitted.
 */
SerialPortStatus
SerialPort_Write(SerialPort *self, const uint8_t *buffer, size_t length, size_t *bytes_written);

/**
 * @brief Deinitializes a serial port instance.
 *
 * @details
 * Dispatches the deinitialization operation to the concrete backend.
 * Releases resources owned by the backend and updates the instance
 * initialization state.
 *
 * @param[in,out] self Pointer to the serial port instance.
 *
 * @return SERIAL_PORT_OK if deinitialization succeeds.
 * @return SERIAL_PORT_ERROR_INVALID_ARGUMENT if an argument is invalid.
 * @return SERIAL_PORT_ERROR_NOT_INITIALIZED if the instance is not initialized.
 * @return SERIAL_PORT_ERROR_IO if backend deinitialization fails.
 *
 * @pre The instance must be initialized.
 *
 * @post The instance is marked as not initialized after successful
 *       deinitialization.
 */
SerialPortStatus SerialPort_Deinit(SerialPort *self);

#endif /* LITTLEBOT_HAL_INTERFACE_SERIAL_PORT_H */
