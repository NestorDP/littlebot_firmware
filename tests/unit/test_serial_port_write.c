#include "serial_port_fixture.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "unity.h"

void setUp(void);
void tearDown(void);

void setUp(void) {
    /* Executed before each test case. */
}

void tearDown(void) {
    /* Executed after each test case. */
}

/**
 * @brief Reject a NULL serial port instance.
 *
 * @test UT-SP-001
 */
static void Test_UT_SP_001_WriteNullInstance(void) {
    const uint8_t data[] = {0x00U, 0x5BU, 0x5DU, 0xFFU};
    size_t bytes_written = SIZE_MAX;
    SerialPortStatus status = SerialPort_Write(
        NULL,
        data,
        sizeof(data),
        &bytes_written
    );
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_INVALID_ARGUMENT, status);
    TEST_ASSERT_EQUAL_UINT64(0U, bytes_written);
}

/**
 * @brief Reject a NULL output counter.
 *
 * @test UT-SP-006
 */
static void Test_UT_SP_006_NullOutputCount(void) {
    SerialPortFixture fixture = {0};
    SerialPortFixture_SetUpActive(&fixture);
    const uint8_t data[] = {0x00U, 0x5BU, 0x5DU, 0xFFU};
    SerialPortStatus status = SerialPort_Write(
        &fixture.port,
        data,
        sizeof(data),
        NULL
    );
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_INVALID_ARGUMENT, status);
    TEST_ASSERT_EQUAL_UINT64(0, fixture.context.write_calls);
    TEST_ASSERT_EQUAL_UINT64(0, fixture.context.tx_length);
    TEST_ASSERT_TRUE(fixture.port.initialized);
}

/**
 * @brief Reject a NULL source with nonzero length.
 *
 * @test UT-SP-007
 */
static void Test_UT_SP_007_NullBuffer(void) {
    SerialPortFixture fixture = {0};
    SerialPortFixture_SetUpActive(&fixture);
    size_t bytes_written = SIZE_MAX;
    SerialPortStatus status = SerialPort_Write(
        &fixture.port,
        NULL,
        4U,
        &bytes_written
    );
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_INVALID_ARGUMENT, status);
    TEST_ASSERT_EQUAL_UINT64(0, bytes_written);
    TEST_ASSERT_EQUAL_UINT64(0, fixture.context.write_calls);
    TEST_ASSERT_EQUAL_UINT64(0, fixture.context.tx_length);
    TEST_ASSERT_TRUE(fixture.port.initialized);
}

/**
 * @brief Reject missing operations and mandatory callbacks.
 *
 * @test UT-SP-002
 */
static void Test_UT_SP_002_InvalidOperations(void) {
    SerialPortFixture fixture = {0};
    SerialPortFixture_SetUpActive(&fixture);
    const uint8_t data[] = {0x00U, 0x5BU, 0x5DU, 0xFFU};
    size_t bytes_written = SIZE_MAX;
    const SerialPortOps *original_ops = fixture.port.ops;
    SerialPortOps invalid_ops = *original_ops;
    fixture.port.ops = NULL;
    SerialPortStatus status = SerialPort_Write(
        &fixture.port,
        data,
        sizeof(data),
        &bytes_written
    );
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_INVALID_ARGUMENT, status);
    TEST_ASSERT_EQUAL_UINT64(0, bytes_written);
    TEST_ASSERT_EQUAL_UINT64(0, fixture.context.write_calls);
    TEST_ASSERT_EQUAL_UINT64(0, fixture.context.tx_length);
    TEST_ASSERT_TRUE(fixture.port.initialized);
    for (size_t i = 0U; i < 4U; ++i) {
        invalid_ops = *original_ops;
        switch (i) {
            case 0U: invalid_ops.initialize = NULL; break;
            case 1U: invalid_ops.read = NULL; break;
            case 2U: invalid_ops.write = NULL; break;
            case 3U: invalid_ops.deinitialize = NULL; break;
            default: TEST_FAIL_MESSAGE("Invalid test index"); break;
        }
        fixture.port.ops = &invalid_ops;
        bytes_written = SIZE_MAX;
        status = SerialPort_Write(&fixture.port, data, sizeof(data), &bytes_written);
        TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_INVALID_ARGUMENT, status);
        TEST_ASSERT_EQUAL_UINT64(0U, bytes_written);
        TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.write_calls);
        TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.tx_length);
        TEST_ASSERT_TRUE(fixture.port.initialized);
    }
}

/**
 * @brief Reject writes from an inactive instance.
 *
 * @test UT-SP-008
 */
static void Test_UT_SP_008_NotInitialized(void) {
    SerialPortFixture fixture = {0};
    SerialPortFixture_SetUp(&fixture);
    const uint8_t data[] = {0x00U, 0x5BU, 0x5DU, 0xFFU};
    size_t bytes_written = SIZE_MAX;
    SerialPortStatus status = SerialPort_Write(
        &fixture.port,
        data,
        sizeof(data),
        &bytes_written
    );
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_NOT_INITIALIZED, status);
    TEST_ASSERT_EQUAL_UINT64(0, bytes_written);
    TEST_ASSERT_EQUAL_UINT64(0, fixture.context.write_calls);
    TEST_ASSERT_EQUAL_UINT64(0, fixture.context.tx_length);
    TEST_ASSERT_FALSE(fixture.port.initialized);
}

/**
 * @brief Accept zero-length writes without dispatch.
 *
 * @test UT-SP-009
 */
static void Test_UT_SP_009_ZeroLength(void) {
    SerialPortFixture fixture = {0};
    SerialPortFixture_SetUpActive(&fixture);
    const uint8_t data[] = {0x00U, 0x5BU, 0x5DU, 0xFFU};
    size_t bytes_written = SIZE_MAX;
    SerialPortStatus status = SerialPort_Write(
        &fixture.port,
        NULL,
        0U,
        &bytes_written
    );
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_EQUAL_UINT64(0, bytes_written);
    TEST_ASSERT_EQUAL_UINT64(0, fixture.context.write_calls);
    TEST_ASSERT_EQUAL_UINT64(0, fixture.context.tx_length);
    TEST_ASSERT_TRUE(fixture.port.initialized);
    bytes_written = SIZE_MAX;
    status = SerialPort_Write(
        &fixture.port,
        data,
        0U,
        &bytes_written
    );
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_EQUAL_UINT64(0, bytes_written);
    TEST_ASSERT_EQUAL_UINT64(0, fixture.context.write_calls);
    TEST_ASSERT_EQUAL_UINT64(0, fixture.context.tx_length);
    TEST_ASSERT_TRUE(fixture.port.initialized);
}

/**
 * @brief Return zero accepted bytes when TX is full.
 *
 * @test UT-SP-013
 */
static void Test_UT_SP_013_FullTxBuffer(void) {
    SerialPortFixture fixture = {0};
    SerialPortFixture_SetUpActive(&fixture);
    const uint8_t data[] = {0x00U, 0x5BU, 0x5DU, 0xFFU};
    size_t bytes_written = SIZE_MAX;
    fixture.context.tx_length = MOCK_SERIAL_TX_CAPACITY;
    fixture.context.tx_buffer[MOCK_SERIAL_TX_CAPACITY - 1U] = 0xA5U;
    SerialPortStatus status = SerialPort_Write(
        &fixture.port,
        data,
        sizeof(data),
        &bytes_written
    );
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_EQUAL_UINT64(0, bytes_written);
    TEST_ASSERT_EQUAL_UINT64(1, fixture.context.write_calls);
    TEST_ASSERT_EQUAL_UINT64(MOCK_SERIAL_TX_CAPACITY, fixture.context.tx_length);
    TEST_ASSERT_TRUE(fixture.port.initialized);
    TEST_ASSERT_EQUAL_UINT8(0xA5U, fixture.context.tx_buffer[MOCK_SERIAL_TX_CAPACITY - 1U]);
}

/**
 * @brief Accept exactly three of eight bytes with limited TX capacity.
 *
 * @test UT-SP-014
 */
static void Test_UT_SP_014_PartialWrite(void) {
    SerialPortFixture fixture = {0};
    SerialPortFixture_SetUpActive(&fixture);
    const uint8_t expected[] = {0U, 0x5BU, 0x5DU, 0xFFU, 4U, 5U, 6U, 7U};
    uint8_t data[] = {0U, 0x5BU, 0x5DU, 0xFFU, 4U, 5U, 6U, 7U};
    size_t bytes_written = SIZE_MAX;
    const size_t offset = MOCK_SERIAL_TX_CAPACITY - 3U;
    fixture.context.tx_length = offset;
    fixture.context.tx_buffer[offset - 1U] = 0xA5U;
    SerialPortStatus status = SerialPort_Write(
        &fixture.port,
        data,
        sizeof(data),
        &bytes_written
    );
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_EQUAL_UINT64(3U, bytes_written);
    TEST_ASSERT_EQUAL_UINT64(1U, fixture.context.write_calls);
    TEST_ASSERT_EQUAL_UINT64(MOCK_SERIAL_TX_CAPACITY, fixture.context.tx_length);
    TEST_ASSERT_TRUE(fixture.port.initialized);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, &fixture.context.tx_buffer[offset], 3U);
    TEST_ASSERT_EQUAL_UINT8(0xA5U, fixture.context.tx_buffer[offset - 1U]);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, data, sizeof(data));
}

/**
 * @brief Accept the complete raw byte stream without modifying the source.
 *
 * @test UT-SP-015
 */
static void Test_UT_SP_015_CompleteWrite(void) {
    SerialPortFixture fixture = {0};
    SerialPortFixture_SetUpActive(&fixture);
    const uint8_t expected[] = {0U, 0x5BU, 0x5DU, 0xFFU};
    uint8_t data[] = {0U, 0x5BU, 0x5DU, 0xFFU};
    size_t bytes_written = SIZE_MAX;
    SerialPortStatus status = SerialPort_Write(
        &fixture.port,
        data,
        sizeof(data),
        &bytes_written
    );
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_EQUAL_UINT64(sizeof(data), bytes_written);
    TEST_ASSERT_EQUAL_UINT64(1U, fixture.context.write_calls);
    TEST_ASSERT_EQUAL_UINT64(sizeof(data), fixture.context.tx_length);
    TEST_ASSERT_TRUE(fixture.port.initialized);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, fixture.context.tx_buffer, sizeof(data));
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, data, sizeof(data));
    TEST_ASSERT_EQUAL_UINT8(0U, fixture.context.tx_buffer[sizeof(data)]);
}

/**
 * @brief Preserve valid transfer progress on an IO error.
 *
 * @test UT-SP-016
 * @test UT-SP-030
 */
static void Test_UT_SP_016_IoErrorWithoutProgress(void) {
    SerialPortFixture fixture = {0};
    SerialPortFixture_SetUpActive(&fixture);
    const uint8_t data[] = {0x00U, 0x5BU, 0x5DU, 0xFFU};
    size_t bytes_written = SIZE_MAX;
    fixture.context.write_status = SERIAL_PORT_ERROR_IO;
    fixture.context.write_limit = 0U;
    SerialPortStatus status = SerialPort_Write(
        &fixture.port,
        data,
        sizeof(data),
        &bytes_written
    );
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_IO, status);
    TEST_ASSERT_EQUAL_UINT64(0U, bytes_written);
    TEST_ASSERT_EQUAL_UINT64(1U, fixture.context.write_calls);
    TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.tx_length);
    TEST_ASSERT_TRUE(fixture.port.initialized);
    TEST_ASSERT_EQUAL_UINT8(0U, fixture.context.tx_buffer[0U]);
}

/**
 * @brief Preserve valid transfer progress on an IO error.
 *
 * @test UT-SP-016
 * @test UT-SP-030
 */
static void Test_UT_SP_016_IoErrorWithProgress(void) {
    SerialPortFixture fixture = {0};
    SerialPortFixture_SetUpActive(&fixture);
    const uint8_t data[] = {0x00U, 0x5BU, 0x5DU, 0xFFU};
    size_t bytes_written = SIZE_MAX;
    fixture.context.write_status = SERIAL_PORT_ERROR_IO;
    fixture.context.write_limit = 2U;
    SerialPortStatus status = SerialPort_Write(
        &fixture.port,
        data,
        sizeof(data),
        &bytes_written
    );
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_IO, status);
    TEST_ASSERT_EQUAL_UINT64(2U, bytes_written);
    TEST_ASSERT_EQUAL_UINT64(1U, fixture.context.write_calls);
    TEST_ASSERT_EQUAL_UINT64(2U, fixture.context.tx_length);
    TEST_ASSERT_TRUE(fixture.port.initialized);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(data, fixture.context.tx_buffer, 2U);
    TEST_ASSERT_EQUAL_UINT8(0U, fixture.context.tx_buffer[2U]);
}

/**
 * @brief Propagate backend argument error without progress.
 *
 * @test UT-SP-030
 */
static void Test_UT_SP_030_BackendInvalidArgument(void) {
    SerialPortFixture fixture = {0};
    SerialPortFixture_SetUpActive(&fixture);
    const uint8_t data[] = {0x00U, 0x5BU, 0x5DU, 0xFFU};
    size_t bytes_written = SIZE_MAX;
    fixture.context.write_status = SERIAL_PORT_ERROR_INVALID_ARGUMENT;
    SerialPortStatus status = SerialPort_Write(
        &fixture.port,
        data,
        sizeof(data),
        &bytes_written
    );
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_INVALID_ARGUMENT, status);
    TEST_ASSERT_EQUAL_UINT64(0U, bytes_written);
    TEST_ASSERT_EQUAL_UINT64(1U, fixture.context.write_calls);
    TEST_ASSERT_EQUAL_UINT64(0, fixture.context.tx_length);
    TEST_ASSERT_TRUE(fixture.port.initialized);
    TEST_ASSERT_EQUAL_UINT8(0U, fixture.context.tx_buffer[0]);
}

/**
 * @brief Reject excessive counts on both OK and IO status.
 *
 * @test UT-SP-031
 * @test UT-SP-017
 */
static void Test_UT_SP_031_InvalidReportedCount(void) {
    const SerialPortStatus statuses[] = {SERIAL_PORT_OK, SERIAL_PORT_ERROR_IO};
    const uint8_t data[] = {0x11U, 0x22U};
    for (size_t i = 0U; i < sizeof(statuses) / sizeof(statuses[0]); ++i) {
        SerialPortFixture fixture = {0};
        SerialPortFixture_SetUpActive(&fixture);
        const SerialPortOps *previous_ops = fixture.port.ops;
        size_t bytes_written = SIZE_MAX;
        fixture.context.write_status = statuses[i];
        fixture.context.override_write_count = true;
        fixture.context.reported_write_count = sizeof(data) + 1U;
        SerialPortStatus status = SerialPort_Write(
            &fixture.port, data, sizeof(data), &bytes_written
        );
        TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_IO, status);
        TEST_ASSERT_EQUAL_UINT64(0U, bytes_written);
        TEST_ASSERT_EQUAL_UINT64(1U, fixture.context.write_calls);
        TEST_ASSERT_EQUAL_UINT64(sizeof(data), fixture.context.tx_length);
        TEST_ASSERT_EQUAL_UINT8_ARRAY(data, fixture.context.tx_buffer, sizeof(data));
        TEST_ASSERT_TRUE(fixture.port.initialized);
        TEST_ASSERT_EQUAL_PTR(previous_ops, fixture.port.ops);
        TEST_ASSERT_EQUAL_PTR(&fixture.context, fixture.port.context);
    }
}

/**
 * @brief Verify observable argument and lifecycle validation precedence.
 *
 * @test UT-SP-029
 * @test UT-SP-022
 */
static void Test_UT_SP_029_ValidationPrecedence(void) {
    SerialPortFixture fixture = {0};
    SerialPortFixture_SetUp(&fixture);
    const uint8_t data[] = {0x00U, 0x5BU, 0x5DU, 0xFFU};
    const SerialPortOps *original_ops = fixture.port.ops;
    const bool states[] = {false, true};
    for (size_t i = 0U; i < sizeof(states) / sizeof(states[0]); ++i) {
        fixture.port.initialized = states[i];
        fixture.port.ops = NULL;
        SerialPortStatus status = SerialPort_Write(&fixture.port, NULL, 1U, NULL);
        TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_INVALID_ARGUMENT, status);
        size_t bytes_written = SIZE_MAX;
        status = SerialPort_Write(&fixture.port, NULL, 1U, &bytes_written);
        TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_INVALID_ARGUMENT, status);
        TEST_ASSERT_EQUAL_UINT64(0U, bytes_written);
        bytes_written = SIZE_MAX;
        status = SerialPort_Write(&fixture.port, data, sizeof(data), &bytes_written);
        TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_INVALID_ARGUMENT, status);
        TEST_ASSERT_EQUAL_UINT64(0U, bytes_written);
        bytes_written = SIZE_MAX;
        status = SerialPort_Write(&fixture.port, NULL, 0U, &bytes_written);
        TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_INVALID_ARGUMENT, status);
        TEST_ASSERT_EQUAL_UINT64(0U, bytes_written);
        TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.write_calls);
        TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.tx_length);
        TEST_ASSERT_TRUE(fixture.port.initialized == states[i]);
    }
    fixture.port.ops = original_ops;
    fixture.port.initialized = false;
    size_t bytes_written = SIZE_MAX;
    SerialPortStatus status = SerialPort_Write(&fixture.port, NULL, 1U, &bytes_written);
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_INVALID_ARGUMENT, status);
    TEST_ASSERT_EQUAL_UINT64(0U, bytes_written);
    bytes_written = SIZE_MAX;
    status = SerialPort_Write(&fixture.port, NULL, 0U, &bytes_written);
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_NOT_INITIALIZED, status);
    TEST_ASSERT_EQUAL_UINT64(0, bytes_written);
    TEST_ASSERT_EQUAL_UINT64(0, fixture.context.write_calls);
    TEST_ASSERT_EQUAL_UINT64(0, fixture.context.tx_length);
    TEST_ASSERT_FALSE(fixture.port.initialized);
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(Test_UT_SP_001_WriteNullInstance);
    RUN_TEST(Test_UT_SP_006_NullOutputCount);
    RUN_TEST(Test_UT_SP_007_NullBuffer);
    RUN_TEST(Test_UT_SP_002_InvalidOperations);
    RUN_TEST(Test_UT_SP_008_NotInitialized);
    RUN_TEST(Test_UT_SP_009_ZeroLength);
    RUN_TEST(Test_UT_SP_013_FullTxBuffer);
    RUN_TEST(Test_UT_SP_014_PartialWrite);
    RUN_TEST(Test_UT_SP_015_CompleteWrite);
    RUN_TEST(Test_UT_SP_016_IoErrorWithoutProgress);
    RUN_TEST(Test_UT_SP_016_IoErrorWithProgress);
    RUN_TEST(Test_UT_SP_030_BackendInvalidArgument);
    RUN_TEST(Test_UT_SP_031_InvalidReportedCount);
    RUN_TEST(Test_UT_SP_029_ValidationPrecedence);

    return UNITY_END();
}
