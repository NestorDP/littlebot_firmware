#include "serial_port_fixture.h"

#include "unity.h"

void SerialPortFixture_SetUp(SerialPortFixture *fixture) {
    TEST_ASSERT_NOT_NULL(fixture);

    *fixture = (SerialPortFixture){0};

    SerialPortStatus status = MockSerialBackend_Reset(
        &fixture->context
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);

    status = MockSerialBackend_Create(
        &fixture->port,
        &fixture->context
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_FALSE(fixture->port.initialized);
}

void SerialPortFixture_SetUpActive(SerialPortFixture *fixture) {
    SerialPortFixture_SetUp(fixture);

    SerialPortStatus status = SerialPort_Init(
        &fixture->port
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_TRUE(fixture->port.initialized);
    TEST_ASSERT_EQUAL_UINT64(
        1U,
        fixture->context.init_calls
    );
}