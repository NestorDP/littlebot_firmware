#ifndef TESTS_UNIT_FIXTURES_SERIAL_PORT_FIXTURE_H
#define TESTS_UNIT_FIXTURES_SERIAL_PORT_FIXTURE_H

#include "littlebot_hal/interface/serial_port.h"
#include "mock_serial_backend.h"

/**
 * @brief Test fixture for the generic serial port interface.
 */
typedef struct {
    SerialPort port;
    MockSerialBackendContext context;
} SerialPortFixture;

/**
 * @brief Prepare a bound but inactive serial port instance.
 *
 * @param fixture Pointer to the test fixture.
 */
void SerialPortFixture_SetUp(SerialPortFixture *fixture);

/**
 * @brief Prepare an initialized serial port instance.
 *
 * @param fixture Pointer to the test fixture.
 */
void SerialPortFixture_SetUpActive(SerialPortFixture *fixture);

#endif