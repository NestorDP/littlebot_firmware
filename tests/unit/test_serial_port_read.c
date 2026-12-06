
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
 * @brief Verify rejection of a NULL serial port instance.
 *
 * @test UT-SP-001
 */
static void Test_UT_SP_001_ReadNullInstance(void) {
    uint8_t buffer[4] = {0};
    size_t bytes_read = SIZE_MAX;

    SerialPortStatus status = SerialPort_Read(
        NULL,
        buffer,
        sizeof(buffer),
        &bytes_read
    );

    TEST_ASSERT_EQUAL_INT(
        SERIAL_PORT_ERROR_INVALID_ARGUMENT,
        status
    );

    TEST_ASSERT_EQUAL_UINT64(0U, bytes_read);
}

/**
 * @brief Verify rejection of a NULL output counter.
 *
 * @test UT-SP-006
 */
static void Test_UT_SP_006_NullOutputCount(void) {
    SerialPortFixture fixture = {0};
    uint8_t buffer[4] = {0};

    SerialPortFixture_SetUpActive(&fixture);

    SerialPortStatus status = SerialPort_Read(
        &fixture.port,
        buffer,
        sizeof(buffer),
        NULL
    );

    TEST_ASSERT_EQUAL_INT(
        SERIAL_PORT_ERROR_INVALID_ARGUMENT,
        status
    );

    TEST_ASSERT_EQUAL_UINT64(
        0U,
        fixture.context.read_calls
    );

    TEST_ASSERT_TRUE(fixture.port.initialized);
}

/**
 * @brief Verify rejection of a NULL destination buffer.
 *
 * @test UT-SP-007
 */
static void Test_UT_SP_007_NullBuffer(void) {
    SerialPortFixture fixture = {0};
    size_t bytes_read = SIZE_MAX;

    SerialPortFixture_SetUpActive(&fixture);

    SerialPortStatus status = SerialPort_Read(
        &fixture.port,
        NULL,
        4U,
        &bytes_read
    );

    TEST_ASSERT_EQUAL_INT(
        SERIAL_PORT_ERROR_INVALID_ARGUMENT,
        status
    );

    TEST_ASSERT_EQUAL_UINT64(0U, bytes_read);
    TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.read_calls);
    TEST_ASSERT_TRUE(fixture.port.initialized);
}

/**
 * @brief Verify rejection of invalid operation tables.
 *
 * @test UT-SP-002
 * @test UT-SP-029
 */
static void Test_UT_SP_002_InvalidOperations(void) {
    SerialPortFixture fixture = {0};

    uint8_t buffer[4] = {0};
    size_t bytes_read = SIZE_MAX;

    SerialPortFixture_SetUpActive(&fixture);

    const SerialPortOps *original_ops = fixture.port.ops;
    SerialPortOps invalid_ops = *original_ops;

    fixture.port.ops = NULL;

    SerialPortStatus status = SerialPort_Read(
        &fixture.port,
        buffer,
        sizeof(buffer),
        &bytes_read
    );

    TEST_ASSERT_EQUAL_INT(
        SERIAL_PORT_ERROR_INVALID_ARGUMENT,
        status
    );

    TEST_ASSERT_EQUAL_UINT64(0U, bytes_read);
    TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.read_calls);
    TEST_ASSERT_TRUE(fixture.port.initialized);

    /* An operations table with a missing callback. */
    invalid_ops.read = NULL;
    fixture.port.ops = &invalid_ops;

    bytes_read = SIZE_MAX;

    status = SerialPort_Read(
        &fixture.port,
        buffer,
        sizeof(buffer),
        &bytes_read
    );

    TEST_ASSERT_EQUAL_INT(
        SERIAL_PORT_ERROR_INVALID_ARGUMENT,
        status
    );

    TEST_ASSERT_EQUAL_UINT64(0U, bytes_read);
    TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.read_calls);
    TEST_ASSERT_TRUE(fixture.port.initialized);
}

/**
 * @brief Verify rejection of reads from an inactive instance.
 *
 * @test UT-SP-008
 */
static void Test_UT_SP_008_NotInitialized(void) {
    SerialPortFixture fixture = {0};

    uint8_t buffer[4] = {0};
    size_t bytes_read = SIZE_MAX;

    SerialPortFixture_SetUp(&fixture);

    SerialPortStatus status = SerialPort_Read(
        &fixture.port,
        buffer,
        sizeof(buffer),
        &bytes_read
    );

    TEST_ASSERT_EQUAL_INT(
        SERIAL_PORT_ERROR_NOT_INITIALIZED,
        status
    );

    TEST_ASSERT_EQUAL_UINT64(0U, bytes_read);
    TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.read_calls);
    TEST_ASSERT_FALSE(fixture.port.initialized);
}

/**
 * @brief Verify zero-capacity reads without backend dispatch.
 *
 * @test UT-SP-009
 */
static void Test_UT_SP_009_ZeroCapacity(void) {
    SerialPortFixture fixture = {0};

    uint8_t buffer = 0xA5U;
    size_t bytes_read = SIZE_MAX;

    SerialPortFixture_SetUpActive(&fixture);

    /* Zero capacity with a NULL buffer. */
    SerialPortStatus status = SerialPort_Read(
        &fixture.port,
        NULL,
        0U,
        &bytes_read
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_EQUAL_UINT64(0U, bytes_read);
    TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.read_calls);

    /* Zero capacity with a valid buffer. */
    bytes_read = SIZE_MAX;

    status = SerialPort_Read(
        &fixture.port,
        &buffer,
        0U,
        &bytes_read
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_EQUAL_UINT64(0U, bytes_read);
    TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.read_calls);
    TEST_ASSERT_EQUAL_UINT8(0xA5U, buffer);
    TEST_ASSERT_TRUE(fixture.port.initialized);
}

/**
 * @brief Verify a read when no data is available.
 *
 * @test UT-SP-010
 */
static void Test_UT_SP_010_EmptyRead(void) {
    SerialPortFixture fixture = {0};

    const uint8_t expected[] = {
        0xAAU, 0xBBU, 0xCCU, 0xDDU
    };

    uint8_t buffer[] = {
        0xAAU, 0xBBU, 0xCCU, 0xDDU
    };

    size_t bytes_read = SIZE_MAX;

    SerialPortFixture_SetUpActive(&fixture);

    SerialPortStatus status = SerialPort_Read(
        &fixture.port,
        buffer,
        sizeof(buffer),
        &bytes_read
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_EQUAL_UINT64(0U, bytes_read);
    TEST_ASSERT_EQUAL_UINT64(1U, fixture.context.read_calls);
    TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.rx_offset);

    TEST_ASSERT_EQUAL_UINT8_ARRAY(
        expected,
        buffer,
        sizeof(expected)
    );

    TEST_ASSERT_TRUE(fixture.port.initialized);
}

/**
 * @brief Verify a partial raw byte-stream transfer.
 *
 * @test UT-SP-011
 */
static void Test_UT_SP_011_PartialRead(void) {
    SerialPortFixture fixture = {0};

    const uint8_t input[] = {
        0x00U,
        0x5BU,
        0x5DU
    };

    const uint8_t expected[] = {
        0x00U, 0x5BU, 0x5DU, 0xA5U,
        0xA5U, 0xA5U, 0xA5U, 0xA5U
    };

    uint8_t buffer[8] = {
        0xA5U, 0xA5U, 0xA5U, 0xA5U,
        0xA5U, 0xA5U, 0xA5U, 0xA5U
    };

    size_t bytes_read = SIZE_MAX;

    SerialPortFixture_SetUpActive(&fixture);

    SerialPortStatus status = MockSerialBackend_LoadRx(
        &fixture.context,
        input,
        sizeof(input)
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);

    status = SerialPort_Read(
        &fixture.port,
        buffer,
        sizeof(buffer),
        &bytes_read
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_EQUAL_UINT64(sizeof(input), bytes_read);
    TEST_ASSERT_EQUAL_UINT64(1U, fixture.context.read_calls);

    TEST_ASSERT_EQUAL_UINT64(
        sizeof(input),
        fixture.context.rx_offset
    );

    TEST_ASSERT_EQUAL_UINT8_ARRAY(
        expected,
        buffer,
        sizeof(expected)
    );

    TEST_ASSERT_TRUE(fixture.port.initialized);
}

/**
 * @brief Verify a complete read with destination guard bytes.
 *
 * @test UT-SP-012
 */
static void Test_UT_SP_012_CompleteRead(void) {
    SerialPortFixture fixture = {0};

    const uint8_t input[] = {
        0x11U, 0x22U, 0x33U, 0x44U
    };

    uint8_t buffer[sizeof(input) + 2U] = {
        0xA5U, 0U, 0U, 0U, 0U, 0x5AU
    };

    size_t bytes_read = SIZE_MAX;

    SerialPortFixture_SetUpActive(&fixture);

    SerialPortStatus status = MockSerialBackend_LoadRx(
        &fixture.context,
        input,
        sizeof(input)
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);

    status = SerialPort_Read(
        &fixture.port,
        &buffer[1],
        sizeof(input),
        &bytes_read
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_EQUAL_UINT64(sizeof(input), bytes_read);
    TEST_ASSERT_EQUAL_UINT64(1U, fixture.context.read_calls);

    TEST_ASSERT_EQUAL_UINT64(
        sizeof(input),
        fixture.context.rx_offset
    );

    TEST_ASSERT_EQUAL_UINT8_ARRAY(
        input,
        &buffer[1],
        sizeof(input)
    );

    /* Verify the destination boundaries. */
    TEST_ASSERT_EQUAL_UINT8(0xA5U, buffer[0]);

    TEST_ASSERT_EQUAL_UINT8(
        0x5AU,
        buffer[sizeof(buffer) - 1U]
    );

    TEST_ASSERT_TRUE(fixture.port.initialized);
}

/**
 * @brief Verify IO error propagation without transfer progress.
 *
 * @test UT-SP-016
 * @test UT-SP-030
 */
static void Test_UT_SP_016_IoErrorWithoutProgress(void) {
    SerialPortFixture fixture = {0};

    const uint8_t input[] = {1U, 2U, 3U, 4U};
    const uint8_t expected[] = {0xAAU, 0xBBU};

    uint8_t buffer[] = {0xAAU, 0xBBU};

    size_t bytes_read = SIZE_MAX;

    SerialPortFixture_SetUpActive(&fixture);

    SerialPortStatus status = MockSerialBackend_LoadRx(
        &fixture.context,
        input,
        sizeof(input)
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);

    fixture.context.read_status = SERIAL_PORT_ERROR_IO;
    fixture.context.read_limit = 0U;

    status = SerialPort_Read(
        &fixture.port,
        buffer,
        sizeof(buffer),
        &bytes_read
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_IO, status);
    TEST_ASSERT_EQUAL_UINT64(0U, bytes_read);
    TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.rx_offset);
    TEST_ASSERT_EQUAL_UINT64(1U, fixture.context.read_calls);

    TEST_ASSERT_EQUAL_UINT8_ARRAY(
        expected,
        buffer,
        sizeof(expected)
    );

    TEST_ASSERT_TRUE(fixture.port.initialized);
}

/**
 * @brief Verify IO error propagation with partial progress.
 *
 * @test UT-SP-016
 * @test UT-SP-030
 */
static void Test_UT_SP_016_IoErrorWithProgress(void) {
    SerialPortFixture fixture = {0};

    const uint8_t input[] = {1U, 2U, 3U, 4U};

    const uint8_t expected[] = {
        1U, 2U, 0xA5U, 0xA5U
    };

    uint8_t buffer[] = {
        0xA5U, 0xA5U, 0xA5U, 0xA5U
    };

    size_t bytes_read = SIZE_MAX;

    SerialPortFixture_SetUpActive(&fixture);

    SerialPortStatus status = MockSerialBackend_LoadRx(
        &fixture.context,
        input,
        sizeof(input)
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);

    fixture.context.read_status = SERIAL_PORT_ERROR_IO;
    fixture.context.read_limit = 2U;

    status = SerialPort_Read(
        &fixture.port,
        buffer,
        sizeof(buffer),
        &bytes_read
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_IO, status);
    TEST_ASSERT_EQUAL_UINT64(2U, bytes_read);
    TEST_ASSERT_EQUAL_UINT64(2U, fixture.context.rx_offset);
    TEST_ASSERT_EQUAL_UINT64(1U, fixture.context.read_calls);

    TEST_ASSERT_EQUAL_UINT8_ARRAY(
        expected,
        buffer,
        sizeof(expected)
    );

    TEST_ASSERT_TRUE(fixture.port.initialized);
}

/**
 * @brief Verify backend INVALID_ARGUMENT propagation.
 *
 * @test UT-SP-030
 */
static void Test_UT_SP_030_BackendInvalidArgument(void) {
    SerialPortFixture fixture = {0};

    const uint8_t input[] = {1U, 2U, 3U, 4U};
    const uint8_t expected[] = {0xAAU, 0xBBU};

    uint8_t buffer[] = {0xAAU, 0xBBU};

    size_t bytes_read = SIZE_MAX;

    SerialPortFixture_SetUpActive(&fixture);

    SerialPortStatus status = MockSerialBackend_LoadRx(
        &fixture.context,
        input,
        sizeof(input)
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);

    fixture.context.read_status =
        SERIAL_PORT_ERROR_INVALID_ARGUMENT;

    status = SerialPort_Read(
        &fixture.port,
        buffer,
        sizeof(buffer),
        &bytes_read
    );

    TEST_ASSERT_EQUAL_INT(
        SERIAL_PORT_ERROR_INVALID_ARGUMENT,
        status
    );

    TEST_ASSERT_EQUAL_UINT64(0U, bytes_read);
    TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.rx_offset);
    TEST_ASSERT_EQUAL_UINT64(1U, fixture.context.read_calls);

    TEST_ASSERT_EQUAL_UINT8_ARRAY(
        expected,
        buffer,
        sizeof(expected)
    );

    TEST_ASSERT_TRUE(fixture.port.initialized);
}

/**
 * @brief Verify detection of an excessive reported count.
 *
 * @test UT-SP-017
 * @test UT-SP-031
 */
static void Test_UT_SP_031_InvalidReportedCount(void) {
    const SerialPortStatus statuses[] = {
        SERIAL_PORT_OK,
        SERIAL_PORT_ERROR_IO
    };

    const uint8_t input[] = {1U, 2U, 3U, 4U};

    for (size_t i = 0U;
         i < (sizeof(statuses) / sizeof(statuses[0]));
         ++i) {

        SerialPortFixture fixture = {0};

        uint8_t buffer[2] = {0};
        size_t bytes_read = SIZE_MAX;

        SerialPortFixture_SetUpActive(&fixture);

        const SerialPortOps *previous_ops = fixture.port.ops;

        SerialPortStatus status = MockSerialBackend_LoadRx(
            &fixture.context,
            input,
            sizeof(input)
        );

        TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);

        fixture.context.read_status = statuses[i];
        fixture.context.override_read_count = true;

        fixture.context.reported_read_count =
            sizeof(buffer) + 1U;

        status = SerialPort_Read(
            &fixture.port,
            buffer,
            sizeof(buffer),
            &bytes_read
        );

        /* Reject the inconsistent backend count. */
        TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_IO, status);
        TEST_ASSERT_EQUAL_UINT64(0U, bytes_read);

        /* The generic interface must not retry automatically. */
        TEST_ASSERT_EQUAL_UINT64(
            1U,
            fixture.context.read_calls
        );

        /* The actual mock transfer remains bounded. */
        TEST_ASSERT_EQUAL_UINT64(
            sizeof(buffer),
            fixture.context.rx_offset
        );

        TEST_ASSERT_EQUAL_UINT8_ARRAY(
            input,
            buffer,
            sizeof(buffer)
        );

        /* Verify preservation of the logical state. */
        TEST_ASSERT_TRUE(fixture.port.initialized);

        TEST_ASSERT_EQUAL_PTR(
            previous_ops,
            fixture.port.ops
        );

        TEST_ASSERT_EQUAL_PTR(
            &fixture.context,
            fixture.port.context
        );
    }
}

/**
 * @brief Verify read argument and lifecycle validation precedence.
 *
 * @test UT-SP-022
 * @test UT-SP-029
 */
static void Test_UT_SP_029_ValidationPrecedence(void) {
    SerialPortFixture fixture = {0};

    uint8_t buffer = 0xA5U;
    size_t bytes_read = SIZE_MAX;

    SerialPortFixture_SetUp(&fixture);

    const SerialPortOps *original_ops = fixture.port.ops;

    const bool states[] = {false, true};

    for (size_t i = 0U;
         i < (sizeof(states) / sizeof(states[0]));
         ++i) {

        fixture.port.initialized = states[i];
        fixture.port.ops = NULL;

        /* NULL output counter takes precedence. */
        SerialPortStatus status = SerialPort_Read(
            &fixture.port,
            NULL,
            1U,
            NULL
        );

        TEST_ASSERT_EQUAL_INT(
            SERIAL_PORT_ERROR_INVALID_ARGUMENT,
            status
        );

        /* NULL buffer with nonzero capacity. */
        bytes_read = SIZE_MAX;

        status = SerialPort_Read(
            &fixture.port,
            NULL,
            1U,
            &bytes_read
        );

        TEST_ASSERT_EQUAL_INT(
            SERIAL_PORT_ERROR_INVALID_ARGUMENT,
            status
        );

        TEST_ASSERT_EQUAL_UINT64(0U, bytes_read);

        /* Invalid operations precede lifecycle validation. */
        bytes_read = SIZE_MAX;

        status = SerialPort_Read(
            &fixture.port,
            &buffer,
            1U,
            &bytes_read
        );

        TEST_ASSERT_EQUAL_INT(
            SERIAL_PORT_ERROR_INVALID_ARGUMENT,
            status
        );

        TEST_ASSERT_EQUAL_UINT64(0U, bytes_read);

        /* Invalid operations precede zero-capacity handling. */
        bytes_read = SIZE_MAX;

        status = SerialPort_Read(
            &fixture.port,
            NULL,
            0U,
            &bytes_read
        );

        TEST_ASSERT_EQUAL_INT(
            SERIAL_PORT_ERROR_INVALID_ARGUMENT,
            status
        );

        TEST_ASSERT_EQUAL_UINT64(0U, bytes_read);

        TEST_ASSERT_EQUAL_UINT64(
            0U,
            fixture.context.read_calls
        );

        TEST_ASSERT_TRUE(
            fixture.port.initialized == states[i]
        );
    }

    /* Restore a valid binding in the inactive state. */
    fixture.port.ops = original_ops;
    fixture.port.initialized = false;

    bytes_read = SIZE_MAX;

    SerialPortStatus status = SerialPort_Read(
        &fixture.port,
        NULL,
        1U,
        &bytes_read
    );

    TEST_ASSERT_EQUAL_INT(
        SERIAL_PORT_ERROR_INVALID_ARGUMENT,
        status
    );

    TEST_ASSERT_EQUAL_UINT64(0U, bytes_read);

    /* Lifecycle validation precedes zero-capacity handling. */
    bytes_read = SIZE_MAX;

    status = SerialPort_Read(
        &fixture.port,
        NULL,
        0U,
        &bytes_read
    );

    TEST_ASSERT_EQUAL_INT(
        SERIAL_PORT_ERROR_NOT_INITIALIZED,
        status
    );

    TEST_ASSERT_EQUAL_UINT64(0U, bytes_read);
    TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.read_calls);
    TEST_ASSERT_EQUAL_UINT8(0xA5U, buffer);
    TEST_ASSERT_FALSE(fixture.port.initialized);
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(Test_UT_SP_001_ReadNullInstance);
    RUN_TEST(Test_UT_SP_006_NullOutputCount);
    RUN_TEST(Test_UT_SP_007_NullBuffer);
    RUN_TEST(Test_UT_SP_002_InvalidOperations);
    RUN_TEST(Test_UT_SP_008_NotInitialized);
    RUN_TEST(Test_UT_SP_009_ZeroCapacity);

    RUN_TEST(Test_UT_SP_010_EmptyRead);
    RUN_TEST(Test_UT_SP_011_PartialRead);
    RUN_TEST(Test_UT_SP_012_CompleteRead);

    RUN_TEST(Test_UT_SP_016_IoErrorWithoutProgress);
    RUN_TEST(Test_UT_SP_016_IoErrorWithProgress);
    RUN_TEST(Test_UT_SP_030_BackendInvalidArgument);

    RUN_TEST(Test_UT_SP_031_InvalidReportedCount);
    RUN_TEST(Test_UT_SP_029_ValidationPrecedence);

    return UNITY_END();
}
