
#include "serial_port_fixture.h"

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
 * @brief Verify rejection of a NULL instance.
 *
 * @test UT-SP-001
 */
static void Test_UT_SP_001_NullInstance(void) {
    SerialPortStatus status = SerialPort_Init(NULL);

    TEST_ASSERT_EQUAL_INT(
        SERIAL_PORT_ERROR_INVALID_ARGUMENT,
        status
    );
}

/**
 * @brief Verify rejection of a NULL operations table.
 *
 * @test UT-SP-002
 */
static void Test_UT_SP_002_NullOperations(void) {
    SerialPortFixture fixture = {0};

    SerialPortFixture_SetUp(&fixture);

    fixture.port.ops = NULL;

    SerialPortStatus status = SerialPort_Init(
        &fixture.port
    );

    TEST_ASSERT_EQUAL_INT(
        SERIAL_PORT_ERROR_INVALID_ARGUMENT,
        status
    );

    TEST_ASSERT_FALSE(fixture.port.initialized);
    TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.init_calls);
}

/**
 * @brief Verify rejection of missing mandatory callbacks.
 *
 * @test UT-SP-002
 */
static void Test_UT_SP_002_MissingCallbacks(void) {
    SerialPortFixture fixture = {0};

    SerialPortFixture_SetUp(&fixture);

    const SerialPortOps *original_ops = fixture.port.ops;

    SerialPortOps invalid_ops = *original_ops;

    fixture.port.ops = &invalid_ops;

    for (size_t i = 0U; i < 4U; ++i) {
        invalid_ops = *original_ops;

        switch (i) {
            case 0U:
                invalid_ops.initialize = NULL;
                break;

            case 1U:
                invalid_ops.read = NULL;
                break;

            case 2U:
                invalid_ops.write = NULL;
                break;

            case 3U:
                invalid_ops.deinitialize = NULL;
                break;

            default:
                TEST_FAIL_MESSAGE("Invalid test case index");
                break;
        }

        SerialPortStatus status = SerialPort_Init(
            &fixture.port
        );

        TEST_ASSERT_EQUAL_INT(
            SERIAL_PORT_ERROR_INVALID_ARGUMENT,
            status
        );

        TEST_ASSERT_FALSE(fixture.port.initialized);
        TEST_ASSERT_EQUAL_UINT64(
            0U,
            fixture.context.init_calls
        );
    }
}

/**
 * @brief Verify rejection of repeated initialization.
 *
 * @test UT-SP-003
 */
static void Test_UT_SP_003_AlreadyInitialized(void) {
    SerialPortFixture fixture = {0};

    SerialPortFixture_SetUpActive(&fixture);

    SerialPortStatus status = SerialPort_Init(
        &fixture.port
    );

    TEST_ASSERT_EQUAL_INT(
        SERIAL_PORT_ERROR_ALREADY_INITIALIZED,
        status
    );

    TEST_ASSERT_TRUE(fixture.port.initialized);
    TEST_ASSERT_EQUAL_UINT64(1U, fixture.context.init_calls);
}

/**
 * @brief Verify successful initialization.
 *
 * @test UT-SP-004
 */
static void Test_UT_SP_004_InitializeSuccess(void) {
    SerialPortFixture fixture = {0};

    SerialPortFixture_SetUp(&fixture);

    const SerialPortOps *previous_ops = fixture.port.ops;

    SerialPortStatus status = SerialPort_Init(
        &fixture.port
    );

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
    TEST_ASSERT_TRUE(fixture.port.initialized);

    TEST_ASSERT_EQUAL_UINT64(
        1U,
        fixture.context.init_calls
    );

    TEST_ASSERT_EQUAL_PTR(
        previous_ops,
        fixture.port.ops
    );

    TEST_ASSERT_EQUAL_PTR(
        &fixture.context,
        fixture.port.context
    );
}

/**
 * @brief Verify initialization failure propagation.
 *
 * @test UT-SP-005
 */
static void Test_UT_SP_005_InitializeFailure(void) {
    const SerialPortStatus statuses[] = {
        SERIAL_PORT_ERROR_INVALID_ARGUMENT,
        SERIAL_PORT_ERROR_IO,
        SERIAL_PORT_ERROR_BUSY
    };

    for (size_t i = 0U;
         i < (sizeof(statuses) / sizeof(statuses[0]));
         ++i) {

        SerialPortFixture fixture = {0};

        SerialPortFixture_SetUp(&fixture);

        fixture.context.init_status = statuses[i];

        SerialPortStatus status = SerialPort_Init(
            &fixture.port
        );

        TEST_ASSERT_EQUAL_INT(statuses[i], status);
        TEST_ASSERT_FALSE(fixture.port.initialized);

        TEST_ASSERT_EQUAL_UINT64(
            1U,
            fixture.context.init_calls
        );
    }
}

/**
 * @brief Verify initialization retry after backend failure.
 *
 * @test UT-SP-025
 */
static void Test_UT_SP_025_RetryAfterFailure(void) {
    const SerialPortStatus statuses[] = {
        SERIAL_PORT_ERROR_INVALID_ARGUMENT,
        SERIAL_PORT_ERROR_IO,
        SERIAL_PORT_ERROR_BUSY
    };

    for (size_t i = 0U;
         i < (sizeof(statuses) / sizeof(statuses[0]));
         ++i) {

        SerialPortFixture fixture = {0};

        SerialPortFixture_SetUp(&fixture);

        fixture.context.init_status = statuses[i];

        SerialPortStatus status = SerialPort_Init(
            &fixture.port
        );

        TEST_ASSERT_EQUAL_INT(statuses[i], status);
        TEST_ASSERT_FALSE(fixture.port.initialized);

        TEST_ASSERT_EQUAL_UINT64(
            1U,
            fixture.context.init_calls
        );

        /* Simulate resolution of the backend failure. */
        fixture.context.init_status = SERIAL_PORT_OK;

        status = SerialPort_Init(&fixture.port);

        TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, status);
        TEST_ASSERT_TRUE(fixture.port.initialized);

        TEST_ASSERT_EQUAL_UINT64(
            2U,
            fixture.context.init_calls
        );
    }
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(Test_UT_SP_001_NullInstance);
    RUN_TEST(Test_UT_SP_002_NullOperations);
    RUN_TEST(Test_UT_SP_002_MissingCallbacks);
    RUN_TEST(Test_UT_SP_003_AlreadyInitialized);
    RUN_TEST(Test_UT_SP_004_InitializeSuccess);
    RUN_TEST(Test_UT_SP_005_InitializeFailure);
    RUN_TEST(Test_UT_SP_025_RetryAfterFailure);

    return UNITY_END();
}
