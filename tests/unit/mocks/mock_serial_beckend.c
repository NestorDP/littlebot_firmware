#include "mock_serial_backend.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static SerialPortStatus MockSerial_Initialize(
    SerialPort *self
);

static SerialPortStatus MockSerial_Read(
    SerialPort *self,
    uint8_t *buffer,
    size_t capacity,
    size_t *bytes_read
);

static SerialPortStatus MockSerial_Write(
    SerialPort *self,
    const uint8_t *buffer,
    size_t length,
    size_t *bytes_written
);

static SerialPortStatus MockSerial_Deinitialize(
    SerialPort *self
);

static const SerialPortOps mock_serial_ops = {
    .initialize = MockSerial_Initialize,
    .read = MockSerial_Read,
    .write = MockSerial_Write,
    .deinitialize = MockSerial_Deinitialize
};

SerialPortStatus MockSerialBackend_Reset(
    MockSerialBackendContext *context
) {
    if (context == NULL) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    *context = (MockSerialBackendContext){0};

    context->init_status = SERIAL_PORT_OK;
    context->read_status = SERIAL_PORT_OK;
    context->write_status = SERIAL_PORT_OK;
    context->deinit_status = SERIAL_PORT_OK;

    context->read_limit = SIZE_MAX;
    context->write_limit = SIZE_MAX;

    return SERIAL_PORT_OK;
}

SerialPortStatus MockSerialBackend_Create(
    SerialPort *serial_port,
    MockSerialBackendContext *context
) {
    if ((serial_port == NULL) || (context == NULL)) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    if (serial_port->initialized) {
        return SERIAL_PORT_ERROR_ALREADY_INITIALIZED;
    }

    serial_port->ops = &mock_serial_ops;
    serial_port->context = context;
    serial_port->initialized = false;

    return SERIAL_PORT_OK;
}

SerialPortStatus MockSerialBackend_LoadRx(
    MockSerialBackendContext *context,
    const uint8_t *data,
    size_t length
) {
    if (context == NULL) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    if ((data == NULL) && (length > 0U)) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    if (length > MOCK_SERIAL_RX_CAPACITY) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    if (length > 0U) {
        (void)memmove(context->rx_buffer, data, length);
    }

    context->rx_length = length;
    context->rx_offset = 0U;

    return SERIAL_PORT_OK;
}

static bool MockSerial_HasValidContext(
    const SerialPort *self
) {
    return (self != NULL) && (self->context != NULL);
}

static bool MockSerial_HasValidRxState(
    const MockSerialBackendContext *context
) {
    return (context->rx_length <= MOCK_SERIAL_RX_CAPACITY) &&
           (context->rx_offset <= context->rx_length);
}

static bool MockSerial_HasValidTxState(
    const MockSerialBackendContext *context
) {
    return context->tx_length <= MOCK_SERIAL_TX_CAPACITY;
}

static SerialPortStatus MockSerial_Initialize(
    SerialPort *self
) {
    if (!MockSerial_HasValidContext(self)) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    MockSerialBackendContext *context = self->context;

    context->init_calls++;

    return context->init_status;
}

static SerialPortStatus MockSerial_Read(
    SerialPort *self,
    uint8_t *buffer,
    size_t capacity,
    size_t *bytes_read
) {
    if (bytes_read == NULL) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    *bytes_read = 0U;

    if (!MockSerial_HasValidContext(self)) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    MockSerialBackendContext *context = self->context;

    context->read_calls++;

    if ((buffer == NULL) && (capacity > 0U)) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    if (!MockSerial_HasValidRxState(context)) {
        return SERIAL_PORT_ERROR_IO;
    }

    if (context->read_status ==
        SERIAL_PORT_ERROR_INVALID_ARGUMENT) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    if ((context->read_status != SERIAL_PORT_OK) &&
        (context->read_status != SERIAL_PORT_ERROR_IO)) {
        return SERIAL_PORT_ERROR_IO;
    }

    size_t available = context->rx_length - context->rx_offset;
    size_t count = capacity;

    if (count > available) {
        count = available;
    }

    if (count > context->read_limit) {
        count = context->read_limit;
    }

    if (count > 0U) {
        (void)memcpy(
            buffer,
            &context->rx_buffer[context->rx_offset],
            count
        );

        context->rx_offset += count;
    }

    *bytes_read = count;

    if (context->override_read_count) {
        *bytes_read = context->reported_read_count;
    }

    return context->read_status;
}

static SerialPortStatus MockSerial_Write(
    SerialPort *self,
    const uint8_t *buffer,
    size_t length,
    size_t *bytes_written
) {
    if (bytes_written == NULL) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    *bytes_written = 0U;

    if (!MockSerial_HasValidContext(self)) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    MockSerialBackendContext *context = self->context;

    context->write_calls++;

    if ((buffer == NULL) && (length > 0U)) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    if (!MockSerial_HasValidTxState(context)) {
        return SERIAL_PORT_ERROR_IO;
    }

    if (context->write_status ==
        SERIAL_PORT_ERROR_INVALID_ARGUMENT) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    if ((context->write_status != SERIAL_PORT_OK) &&
        (context->write_status != SERIAL_PORT_ERROR_IO)) {
        return SERIAL_PORT_ERROR_IO;
    }

    size_t available = MOCK_SERIAL_TX_CAPACITY -
                       context->tx_length;

    size_t count = length;

    if (count > available) {
        count = available;
    }

    if (count > context->write_limit) {
        count = context->write_limit;
    }

    if (count > 0U) {
        (void)memcpy(
            &context->tx_buffer[context->tx_length],
            buffer,
            count
        );

        context->tx_length += count;
    }

    *bytes_written = count;

    if (context->override_write_count) {
        *bytes_written = context->reported_write_count;
    }

    return context->write_status;
}

static SerialPortStatus MockSerial_Deinitialize(
    SerialPort *self
) {
    if (!MockSerial_HasValidContext(self)) {
        return SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    }

    MockSerialBackendContext *context = self->context;

    context->deinit_calls++;

    return context->deinit_status;
}