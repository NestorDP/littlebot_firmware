#include "mock_serial_backend.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unity.h"

#ifdef NDEBUG
#error "Unit tests require assertions to be enabled."
#endif

typedef struct {
    SerialPort port;
    MockSerialBackendContext context;
} MockSerialFixture;

static void Fixture_SetUp(MockSerialFixture *fixture) {
    TEST_ASSERT_NOT_NULL(fixture);

    *fixture = (MockSerialFixture){0};

    TEST_ASSERT_EQUAL_INT(
        SERIAL_PORT_OK,
        MockSerialBackend_Reset(&fixture->context)
    );

    TEST_ASSERT_EQUAL_INT(
        SERIAL_PORT_OK,
        MockSerialBackend_Create(
            &fixture->port,
            &fixture->context
        )
    );
}

void setUp(void) {
    /* Executed before each test case. */
}

void tearDown(void) {
    /* Executed after each test case. */
}

/**
 * @brief Verify the default state of the mock backend.
 *
 * @test UT-MSB-001
 */
static void Test_UT_MSB_001_ResetDefaults(void) {
    MockSerialBackendContext context = {0};

    context.init_status = SERIAL_PORT_ERROR_IO;
    context.read_status = SERIAL_PORT_ERROR_IO;
    context.write_status = SERIAL_PORT_ERROR_IO;
    context.deinit_status = SERIAL_PORT_ERROR_IO;

    context.init_calls = 10U;
    context.read_calls = 20U;
    context.write_calls = 30U;
    context.deinit_calls = 40U;

    context.rx_length = 10U;
    context.rx_offset = 5U;
    context.tx_length = 10U;

    context.read_limit = 2U;
    context.write_limit = 3U;

    context.override_read_count = true;
    context.override_write_count = true;

    context.reported_read_count = 10U;
    context.reported_write_count = 20U;

    (void)memset(
        context.rx_buffer,
        0xA5,
        sizeof(context.rx_buffer)
    );

    (void)memset(
        context.tx_buffer,
        0x5A,
        sizeof(context.tx_buffer)
    );

    SerialPortStatus status =
        MockSerialBackend_Reset(&context);

    /* Operation result */
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);

    /* Default operation statuses */
    TEST_ASSERT_EQUAL_INT(
        SERIAL_PORT_OK,
        context.init_status
    );

    TEST_ASSERT_EQUAL_INT(
        SERIAL_PORT_OK,
        context.read_status
    );

    TEST_ASSERT_EQUAL_INT(
        SERIAL_PORT_OK,
        context.write_status
    );

    TEST_ASSERT_EQUAL_INT(
        SERIAL_PORT_OK,
        context.deinit_status
    );

    /* Invocation counters */
    TEST_ASSERT_EQUAL_UINT64(0U, context.init_calls);
    TEST_ASSERT_EQUAL_UINT64(0U, context.read_calls);
    TEST_ASSERT_EQUAL_UINT64(0U, context.write_calls);
    TEST_ASSERT_EQUAL_UINT64(0U, context.deinit_calls);

    /* Buffer state */
    TEST_ASSERT_EQUAL_UINT64(0U, context.rx_length);
    TEST_ASSERT_EQUAL_UINT64(0U, context.rx_offset);
    TEST_ASSERT_EQUAL_UINT64(0U, context.tx_length);

    /* Transfer limits */
    TEST_ASSERT_EQUAL_UINT64(
        SIZE_MAX,
        context.read_limit
    );

    TEST_ASSERT_EQUAL_UINT64(
        SIZE_MAX,
        context.write_limit
    );

    /* Fault injection configuration */
    TEST_ASSERT_FALSE(context.override_read_count);
    TEST_ASSERT_FALSE(context.override_write_count);

    TEST_ASSERT_EQUAL_UINT64(
        0U,
        context.reported_read_count
    );

    TEST_ASSERT_EQUAL_UINT64(
        0U,
        context.reported_write_count
    );

    /* Buffer contents */
    for (size_t i = 0U;
         i < sizeof(context.rx_buffer);
         ++i) {
        TEST_ASSERT_EQUAL_UINT8(
            0U,
            context.rx_buffer[i]
        );
    }

    for (size_t i = 0U;
         i < sizeof(context.tx_buffer);
         ++i) {
        TEST_ASSERT_EQUAL_UINT8(
            0U,
            context.tx_buffer[i]
        );
    }
}

/**
 * @brief Verify the mock backend binding.
 *
 * @test UT-MSB-002
 */
static void Test_UT_MSB_002_CreateBinding(void) {
    MockSerialFixture fixture;

    Fixture_SetUp(&fixture);

    TEST_ASSERT_NOT_NULL(fixture.port.ops);

    TEST_ASSERT_EQUAL_PTR(
        &fixture.context,
        fixture.port.context
    );

    TEST_ASSERT_FALSE(fixture.port.initialized);

    TEST_ASSERT_TRUE(
        fixture.port.ops->initialize != NULL
    );

    TEST_ASSERT_TRUE(
        fixture.port.ops->read != NULL
    );

    TEST_ASSERT_TRUE(
        fixture.port.ops->write != NULL
    );

    TEST_ASSERT_TRUE(
        fixture.port.ops->deinitialize != NULL
    );
}

/* UT-MSB-003 */
static void Test_UT_MSB_003_RejectActiveRebinding(void) {
    MockSerialFixture fixture = {0};
    MockSerialBackendContext new_context = {0};
    SerialPortStatus status = SERIAL_PORT_OK;

    Fixture_SetUp(&fixture);

    const SerialPortOps *previous_ops = fixture.port.ops;

    status = MockSerialBackend_Reset(&new_context);
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);

    /* Simulate an active generic interface instance. */
    fixture.port.initialized = true;

    status = MockSerialBackend_Create(
        &fixture.port,
        &new_context
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_ALREADY_INITIALIZED, status);
    TEST_ASSERT_TRUE(fixture.port.initialized);
    TEST_ASSERT_EQUAL_PTR(&fixture.context, fixture.port.context);
    TEST_ASSERT_EQUAL_PTR(previous_ops, fixture.port.ops);
}

/* UT-MSB-004 */
static void Test_UT_MSB_004_LoadRxData(void) {
    MockSerialFixture fixture = {0};
    const uint8_t data[] = {0x10U, 0x20U, 0x30U};
    const uint8_t replacement[] = {0x40U, 0x50U};

    SerialPortStatus status = SERIAL_PORT_OK;

    Fixture_SetUp(&fixture);

    status = MockSerialBackend_LoadRx(
        &fixture.context,
        data,
        sizeof(data)
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_EQUAL_UINT64(sizeof(data), fixture.context.rx_length);
    TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.rx_offset);

    TEST_ASSERT_EQUAL_UINT8_ARRAY(data, fixture.context.rx_buffer, sizeof(data));

    fixture.context.rx_offset = 1U;

    status = MockSerialBackend_LoadRx(
        &fixture.context,
        replacement,
        sizeof(replacement)
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_EQUAL_UINT64(sizeof(replacement), fixture.context.rx_length);
    TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.rx_offset);

    TEST_ASSERT_EQUAL_UINT8_ARRAY(replacement, fixture.context.rx_buffer, sizeof(replacement));
}

/* UT-MSB-005 */
static void Test_UT_MSB_005_RejectOversizedRxData(void) {
    MockSerialFixture fixture = {0};

    const uint8_t data[] = {0x10U, 0x20U};

    uint8_t oversized[MOCK_SERIAL_RX_CAPACITY + 1U] = {0};

    SerialPortStatus status = SERIAL_PORT_OK;

    Fixture_SetUp(&fixture);

    status = MockSerialBackend_LoadRx(
        &fixture.context,
        data,
        sizeof(data)
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);

    status = MockSerialBackend_LoadRx(
        &fixture.context,
        oversized,
        sizeof(oversized)
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_INVALID_ARGUMENT, status);
    TEST_ASSERT_EQUAL_UINT64(sizeof(data), fixture.context.rx_length);
    TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.rx_offset);

    TEST_ASSERT_EQUAL_UINT8_ARRAY(data, fixture.context.rx_buffer, sizeof(data));
}

/* UT-MSB-006 */
static void Test_UT_MSB_006_InitializeCallback(void) {
    MockSerialFixture fixture = {0};
    SerialPortStatus status = SERIAL_PORT_OK;

    const SerialPortStatus statuses[] = {
        SERIAL_PORT_OK,
        SERIAL_PORT_ERROR_INVALID_ARGUMENT,
        SERIAL_PORT_ERROR_IO,
        SERIAL_PORT_ERROR_BUSY
    };

    Fixture_SetUp(&fixture);

    for (size_t i = 0U;
         i < (sizeof(statuses) / sizeof(statuses[0]));
         i++) {

        fixture.context.init_status = statuses[i];

        status = fixture.port.ops->initialize(
            &fixture.port
        );

        TEST_ASSERT_EQUAL_INT(statuses[i], status);
        TEST_ASSERT_EQUAL_UINT64((i + 1U), fixture.context.init_calls);

        /* Backend must not manage generic lifecycle state. */
        TEST_ASSERT_FALSE(fixture.port.initialized);
    }
}

/**
 * @brief Verify a complete read operation.
 *
 * @test UT-MSB-007
 */
static void Test_UT_MSB_007_ReadComplete(void) {
    MockSerialFixture fixture;

    const uint8_t input[] = {
        0x11U,
        0x22U,
        0x33U,
        0x44U
    };

    uint8_t output[sizeof(input)] = {0};

    size_t bytes_read = 0U;

    Fixture_SetUp(&fixture);

    TEST_ASSERT_EQUAL_INT(
        SERIAL_PORT_OK,
        MockSerialBackend_LoadRx(
            &fixture.context,
            input,
            sizeof(input)
        )
    );

    SerialPortStatus status =
        fixture.port.ops->read(
            &fixture.port,
            output,
            sizeof(output),
            &bytes_read
        );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);

    TEST_ASSERT_EQUAL_UINT64(
        sizeof(input),
        bytes_read
    );

    TEST_ASSERT_EQUAL_UINT8_ARRAY(
        input,
        output,
        sizeof(input)
    );

    TEST_ASSERT_EQUAL_UINT64(
        sizeof(input),
        fixture.context.rx_offset
    );

    TEST_ASSERT_EQUAL_UINT64(
        1U,
        fixture.context.read_calls
    );
}

/* UT-MSB-008 */
static void Test_UT_MSB_008_ReadPartial(void) {
    MockSerialFixture fixture = {0};

    const uint8_t data[] = {1U, 2U, 3U, 4U};
    uint8_t buffer[4] = {0};

    size_t bytes_read = 0U;
    SerialPortStatus status = SERIAL_PORT_OK;

    Fixture_SetUp(&fixture);

    status = MockSerialBackend_LoadRx(
        &fixture.context,
        data,
        sizeof(data)
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);

    fixture.context.read_limit = 2U;

    status = fixture.port.ops->read(
        &fixture.port,
        buffer,
        sizeof(buffer),
        &bytes_read
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_EQUAL_UINT64(2U, bytes_read);
    TEST_ASSERT_EQUAL_UINT64(2U, fixture.context.rx_offset);
    TEST_ASSERT_EQUAL_UINT64(1U, fixture.context.read_calls);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(data, buffer, 2U);

    /* Bytes outside the transfer must remain unchanged. */
    TEST_ASSERT_EQUAL_UINT8(0U, buffer[2]);
    TEST_ASSERT_EQUAL_UINT8(0U, buffer[3]);
}

/* UT-MSB-009 */
static void Test_UT_MSB_009_ReadEmpty(void) {
    MockSerialFixture fixture = {0};

    uint8_t buffer[2] = {0xAAU, 0xBBU};

    size_t bytes_read = SIZE_MAX;
    SerialPortStatus status = SERIAL_PORT_OK;

    Fixture_SetUp(&fixture);

    status = fixture.port.ops->read(
        &fixture.port,
        buffer,
        sizeof(buffer),
        &bytes_read
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_EQUAL_UINT64(0U, bytes_read);
    TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.rx_offset);
    TEST_ASSERT_EQUAL_UINT64(1U, fixture.context.read_calls);

    TEST_ASSERT_EQUAL_UINT8(0xAAU, buffer[0]);
    TEST_ASSERT_EQUAL_UINT8(0xBBU, buffer[1]);
}

/* UT-MSB-010 */
static void Test_UT_MSB_010_ReadSuccessiveTransfers(void) {
    MockSerialFixture fixture = {0};

    const uint8_t data[] = {1U, 2U, 3U, 4U};
    uint8_t buffer[4] = {0};

    size_t bytes_read = 0U;
    SerialPortStatus status = SERIAL_PORT_OK;

    Fixture_SetUp(&fixture);

    status = MockSerialBackend_LoadRx(
        &fixture.context,
        data,
        sizeof(data)
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);

    fixture.context.read_limit = 2U;

    status = fixture.port.ops->read(
        &fixture.port,
        buffer,
        2U,
        &bytes_read
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_EQUAL_UINT64(2U, bytes_read);

    status = fixture.port.ops->read(
        &fixture.port,
        &buffer[2],
        2U,
        &bytes_read
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_EQUAL_UINT64(2U, bytes_read);

    TEST_ASSERT_EQUAL_UINT64(2U, fixture.context.read_calls);
    TEST_ASSERT_EQUAL_UINT64(sizeof(data), fixture.context.rx_offset);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(data, buffer, sizeof(data));
}

/* UT-MSB-011 */
static void Test_UT_MSB_011_WriteComplete(void) {
    MockSerialFixture fixture = {0};

    const uint8_t data[] = {1U, 2U, 3U, 4U};

    size_t bytes_written = 0U;
    SerialPortStatus status = SERIAL_PORT_OK;

    Fixture_SetUp(&fixture);

    status = fixture.port.ops->write(
        &fixture.port,
        data,
        sizeof(data),
        &bytes_written
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_EQUAL_UINT64(sizeof(data), bytes_written);
    TEST_ASSERT_EQUAL_UINT64(sizeof(data), fixture.context.tx_length);
    TEST_ASSERT_EQUAL_UINT64(1U, fixture.context.write_calls);

    TEST_ASSERT_EQUAL_UINT8_ARRAY(data, fixture.context.tx_buffer, sizeof(data));
}

/* UT-MSB-012 */
static void Test_UT_MSB_012_WritePartial(void) {
    MockSerialFixture fixture = {0};

    const uint8_t data[] = {1U, 2U, 3U, 4U};

    size_t bytes_written = 0U;
    SerialPortStatus status = SERIAL_PORT_OK;

    Fixture_SetUp(&fixture);

    fixture.context.write_limit = 2U;

    status = fixture.port.ops->write(
        &fixture.port,
        data,
        sizeof(data),
        &bytes_written
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_EQUAL_UINT64(2U, bytes_written);
    TEST_ASSERT_EQUAL_UINT64(2U, fixture.context.tx_length);
    TEST_ASSERT_EQUAL_UINT64(1U, fixture.context.write_calls);

    TEST_ASSERT_EQUAL_UINT8_ARRAY(data, fixture.context.tx_buffer, 2U);

    TEST_ASSERT_EQUAL_UINT8(0U, fixture.context.tx_buffer[2]);
}

/* UT-MSB-013 */
static void Test_UT_MSB_013_WriteFullBuffer(void) {
    MockSerialFixture fixture = {0};

    const uint8_t data[] = {0xAAU, 0xBBU};

    size_t bytes_written = SIZE_MAX;
    SerialPortStatus status = SERIAL_PORT_OK;

    Fixture_SetUp(&fixture);

    fixture.context.tx_length = MOCK_SERIAL_TX_CAPACITY;

    status = fixture.port.ops->write(
        &fixture.port,
        data,
        sizeof(data),
        &bytes_written
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_EQUAL_UINT64(0U, bytes_written);
    TEST_ASSERT_EQUAL_UINT64(1U, fixture.context.write_calls);
    TEST_ASSERT_EQUAL_UINT64(MOCK_SERIAL_TX_CAPACITY, fixture.context.tx_length);
}

/* UT-MSB-014 */
static void Test_UT_MSB_014_WriteSuccessiveTransfers(void) {
    MockSerialFixture fixture = {0};

    const uint8_t data[] = {1U, 2U, 3U, 4U};

    size_t bytes_written = 0U;
    SerialPortStatus status = SERIAL_PORT_OK;

    Fixture_SetUp(&fixture);

    status = fixture.port.ops->write(
        &fixture.port,
        data,
        2U,
        &bytes_written
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_EQUAL_UINT64(2U, bytes_written);

    status = fixture.port.ops->write(
        &fixture.port,
        &data[2],
        2U,
        &bytes_written
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_EQUAL_UINT64(2U, bytes_written);

    TEST_ASSERT_EQUAL_UINT64(2U, fixture.context.write_calls);
    TEST_ASSERT_EQUAL_UINT64(sizeof(data), fixture.context.tx_length);

    TEST_ASSERT_EQUAL_UINT8_ARRAY(data, fixture.context.tx_buffer, sizeof(data));
}

/* UT-MSB-015 */
static void Test_UT_MSB_015_PartialProgressOnIoError(void) {
    MockSerialFixture fixture = {0};

    const uint8_t data[] = {1U, 2U, 3U, 4U};
    uint8_t buffer[4] = {0};

    size_t count = 0U;
    SerialPortStatus status = SERIAL_PORT_OK;

    Fixture_SetUp(&fixture);

    status = MockSerialBackend_LoadRx(
        &fixture.context,
        data,
        sizeof(data)
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);

    fixture.context.read_status = SERIAL_PORT_ERROR_IO;
    fixture.context.read_limit = 2U;

    status = fixture.port.ops->read(
        &fixture.port,
        buffer,
        sizeof(buffer),
        &count
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_IO, status);
    TEST_ASSERT_EQUAL_UINT64(2U, count);
    TEST_ASSERT_EQUAL_UINT64(2U, fixture.context.rx_offset);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(data, buffer, 2U);

    fixture.context.write_status = SERIAL_PORT_ERROR_IO;
    fixture.context.write_limit = 2U;

    status = fixture.port.ops->write(
        &fixture.port,
        data,
        sizeof(data),
        &count
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_IO, status);
    TEST_ASSERT_EQUAL_UINT64(2U, count);
    TEST_ASSERT_EQUAL_UINT64(2U, fixture.context.tx_length);

    TEST_ASSERT_EQUAL_UINT8_ARRAY(data, fixture.context.tx_buffer, 2U);
}

/* UT-MSB-016 */
static void Test_UT_MSB_016_NoProgressOnInvalidArgument(void) {
    MockSerialFixture fixture = {0};

    const uint8_t data[] = {1U, 2U};
    uint8_t buffer[2] = {0xAAU, 0xBBU};

    size_t count = SIZE_MAX;
    SerialPortStatus status = SERIAL_PORT_OK;

    Fixture_SetUp(&fixture);

    status = MockSerialBackend_LoadRx(
        &fixture.context,
        data,
        sizeof(data)
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);

    fixture.context.read_status =
        SERIAL_PORT_ERROR_INVALID_ARGUMENT;

    status = fixture.port.ops->read(
        &fixture.port,
        buffer,
        sizeof(buffer),
        &count
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_INVALID_ARGUMENT, status);
    TEST_ASSERT_EQUAL_UINT64(0U, count);
    TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.rx_offset);
    TEST_ASSERT_EQUAL_UINT64(1U, fixture.context.read_calls);

    TEST_ASSERT_EQUAL_UINT8(0xAAU, buffer[0]);
    TEST_ASSERT_EQUAL_UINT8(0xBBU, buffer[1]);

    fixture.context.write_status =
        SERIAL_PORT_ERROR_INVALID_ARGUMENT;

    count = SIZE_MAX;

    status = fixture.port.ops->write(
        &fixture.port,
        data,
        sizeof(data),
        &count
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_INVALID_ARGUMENT, status);
    TEST_ASSERT_EQUAL_UINT64(0U, count);
    TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.tx_length);
    TEST_ASSERT_EQUAL_UINT64(1U, fixture.context.write_calls);
    TEST_ASSERT_EQUAL_UINT8(0U, fixture.context.tx_buffer[0]);
}

/* UT-MSB-017 */
static void Test_UT_MSB_017_ReadCountFaultInjection(void) {
    MockSerialFixture fixture = {0};

    const uint8_t data[] = {1U, 2U, 3U, 4U};
    uint8_t buffer[2] = {0};

    size_t bytes_read = 0U;
    SerialPortStatus status = SERIAL_PORT_OK;

    Fixture_SetUp(&fixture);

    status = MockSerialBackend_LoadRx(
        &fixture.context,
        data,
        sizeof(data)
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);

    fixture.context.override_read_count = true;
    fixture.context.reported_read_count = 10U;

    status = fixture.port.ops->read(
        &fixture.port,
        buffer,
        sizeof(buffer),
        &bytes_read
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);

    /* Intentionally incorrect reported count. */
    TEST_ASSERT_EQUAL_UINT64(10U, bytes_read);

    /* Actual transfer remains bounded. */
    TEST_ASSERT_EQUAL_UINT64(sizeof(buffer), fixture.context.rx_offset);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(data, buffer, sizeof(buffer));
}

/* UT-MSB-018 */
static void Test_UT_MSB_018_WriteCountFaultInjection(void) {
    MockSerialFixture fixture = {0};

    const uint8_t data[] = {1U, 2U};

    size_t bytes_written = 0U;
    SerialPortStatus status = SERIAL_PORT_OK;

    Fixture_SetUp(&fixture);

    fixture.context.override_write_count = true;
    fixture.context.reported_write_count = 10U;

    status = fixture.port.ops->write(
        &fixture.port,
        data,
        sizeof(data),
        &bytes_written
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_EQUAL_UINT64(10U, bytes_written);

    TEST_ASSERT_EQUAL_UINT64(sizeof(data), fixture.context.tx_length);

    TEST_ASSERT_EQUAL_UINT8_ARRAY(data, fixture.context.tx_buffer, sizeof(data));
}

/* UT-MSB-019 */
static void Test_UT_MSB_019_InvalidRxState(void) {
    MockSerialFixture fixture = {0};

    uint8_t buffer[4] = {0};

    size_t bytes_read = SIZE_MAX;
    SerialPortStatus status = SERIAL_PORT_OK;

    Fixture_SetUp(&fixture);

    fixture.context.rx_length = 2U;
    fixture.context.rx_offset = 5U;

    status = fixture.port.ops->read(
        &fixture.port,
        buffer,
        sizeof(buffer),
        &bytes_read
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_IO, status);
    TEST_ASSERT_EQUAL_UINT64(0U, bytes_read);
    TEST_ASSERT_EQUAL_UINT64(5U, fixture.context.rx_offset);

    /* Second invariant violation. */
    fixture.context.rx_offset = 0U;
    fixture.context.rx_length = MOCK_SERIAL_RX_CAPACITY + 1U;

    bytes_read = SIZE_MAX;

    status = fixture.port.ops->read(
        &fixture.port,
        buffer,
        sizeof(buffer),
        &bytes_read
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_IO, status);
    TEST_ASSERT_EQUAL_UINT64(0U, bytes_read);
    TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.rx_offset);
}

/* UT-MSB-020 */
static void Test_UT_MSB_020_InvalidTxState(void) {
    MockSerialFixture fixture = {0};

    const uint8_t data[] = {1U, 2U};

    size_t bytes_written = SIZE_MAX;
    SerialPortStatus status = SERIAL_PORT_OK;

    Fixture_SetUp(&fixture);

    fixture.context.tx_length = MOCK_SERIAL_TX_CAPACITY + 1U;

    status = fixture.port.ops->write(
        &fixture.port,
        data,
        sizeof(data),
        &bytes_written
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_IO, status);
    TEST_ASSERT_EQUAL_UINT64(0U, bytes_written);

    TEST_ASSERT_EQUAL_UINT64((MOCK_SERIAL_TX_CAPACITY + 1U), fixture.context.tx_length);
}


/* UT-MSB-021 */
static void Test_UT_MSB_021_DeinitializeCallback(void) {
    MockSerialFixture fixture = {0};

    SerialPortStatus status = SERIAL_PORT_OK;

    const SerialPortStatus statuses[] = {
        SERIAL_PORT_OK,
        SERIAL_PORT_ERROR_INVALID_ARGUMENT,
        SERIAL_PORT_ERROR_IO,
        SERIAL_PORT_ERROR_BUSY
    };

    Fixture_SetUp(&fixture);

    fixture.port.initialized = true;

    for (size_t i = 0U;
         i < (sizeof(statuses) / sizeof(statuses[0]));
         i++) {

        fixture.context.deinit_status = statuses[i];

        status = fixture.port.ops->deinitialize(
            &fixture.port
        );

        TEST_ASSERT_EQUAL_INT(statuses[i], status);
        TEST_ASSERT_EQUAL_UINT64((i + 1U), fixture.context.deinit_calls);

        /* Generic lifecycle state must remain unchanged. */
        TEST_ASSERT_TRUE(fixture.port.initialized);
    }
}

/* UT-MSB-022 */
static void Test_UT_MSB_022_IndependentInstances(void) {
    MockSerialFixture first = {0};
    MockSerialFixture second = {0};

    const uint8_t data[] = {1U, 2U};

    size_t bytes_written = 0U;
    SerialPortStatus status = SERIAL_PORT_OK;

    Fixture_SetUp(&first);
    Fixture_SetUp(&second);

    first.context.init_status = SERIAL_PORT_ERROR_IO;

    status = first.port.ops->initialize(&first.port);

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_IO, status);
    TEST_ASSERT_EQUAL_UINT64(1U, first.context.init_calls);
    TEST_ASSERT_EQUAL_UINT64(0U, second.context.init_calls);

    status = second.port.ops->initialize(&second.port);

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_EQUAL_UINT64(1U, second.context.init_calls);

    status = first.port.ops->write(
        &first.port,
        data,
        sizeof(data),
        &bytes_written
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_EQUAL_UINT64(sizeof(data), bytes_written);

    TEST_ASSERT_EQUAL_UINT64(sizeof(data), first.context.tx_length);
    TEST_ASSERT_EQUAL_UINT64(0U, second.context.tx_length);

    TEST_ASSERT_EQUAL_UINT64(1U, first.context.write_calls);
    TEST_ASSERT_EQUAL_UINT64(0U, second.context.write_calls);

    TEST_ASSERT_EQUAL_PTR(second.port.ops, first.port.ops);
    TEST_ASSERT_TRUE(first.port.context != second.port.context);
}


int main(void) {
    UNITY_BEGIN();

    RUN_TEST(Test_UT_MSB_001_ResetDefaults);
    RUN_TEST(Test_UT_MSB_002_CreateBinding);
    RUN_TEST(Test_UT_MSB_003_RejectActiveRebinding);
    RUN_TEST(Test_UT_MSB_004_LoadRxData);
    RUN_TEST(Test_UT_MSB_005_RejectOversizedRxData);
    RUN_TEST(Test_UT_MSB_006_InitializeCallback);

    RUN_TEST(Test_UT_MSB_007_ReadComplete);
    RUN_TEST(Test_UT_MSB_008_ReadPartial);
    RUN_TEST(Test_UT_MSB_009_ReadEmpty);
    RUN_TEST(Test_UT_MSB_010_ReadSuccessiveTransfers);

    RUN_TEST(Test_UT_MSB_011_WriteComplete);
    RUN_TEST(Test_UT_MSB_012_WritePartial);
    RUN_TEST(Test_UT_MSB_013_WriteFullBuffer);
    RUN_TEST(Test_UT_MSB_014_WriteSuccessiveTransfers);

    RUN_TEST(Test_UT_MSB_015_PartialProgressOnIoError);
    RUN_TEST(Test_UT_MSB_016_NoProgressOnInvalidArgument);

    RUN_TEST(Test_UT_MSB_017_ReadCountFaultInjection);
    RUN_TEST(Test_UT_MSB_018_WriteCountFaultInjection);

    RUN_TEST(Test_UT_MSB_019_InvalidRxState);
    RUN_TEST(Test_UT_MSB_020_InvalidTxState);

    RUN_TEST(Test_UT_MSB_021_DeinitializeCallback);
    RUN_TEST(Test_UT_MSB_022_IndependentInstances);

    return UNITY_END();
}