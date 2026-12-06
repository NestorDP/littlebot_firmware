#ifndef TESTS_UNIT_MOCKS_MOCK_SERIAL_BACKEND_H
#define TESTS_UNIT_MOCKS_MOCK_SERIAL_BACKEND_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "littlebot_hal/interface/serial_port.h"

#define MOCK_SERIAL_RX_CAPACITY (256U)
#define MOCK_SERIAL_TX_CAPACITY (256U)

typedef struct {
    /* Configurable operation results. */
    SerialPortStatus init_status;
    SerialPortStatus read_status;
    SerialPortStatus write_status;
    SerialPortStatus deinit_status;

    /* Backend callback invocation counters. */
    size_t init_calls;
    size_t read_calls;
    size_t write_calls;
    size_t deinit_calls;

    /* Simulated reception buffer. */
    uint8_t rx_buffer[MOCK_SERIAL_RX_CAPACITY];
    size_t rx_length;
    size_t rx_offset;
    size_t read_limit;

    /* Simulated transmission buffer. */
    uint8_t tx_buffer[MOCK_SERIAL_TX_CAPACITY];
    size_t tx_length;
    size_t write_limit;

    /* Transfer-count fault injection. */
    bool override_read_count;
    bool override_write_count;
    size_t reported_read_count;
    size_t reported_write_count;

} MockSerialBackendContext;

SerialPortStatus MockSerialBackend_Create(
    SerialPort *serial_port,
    MockSerialBackendContext *context
);

SerialPortStatus MockSerialBackend_Reset(
    MockSerialBackendContext *context
);

SerialPortStatus MockSerialBackend_LoadRx(
    MockSerialBackendContext *context,
    const uint8_t *data,
    size_t length
);

#endif /* TESTS_UNIT_MOCKS_MOCK_SERIAL_BACKEND_H */