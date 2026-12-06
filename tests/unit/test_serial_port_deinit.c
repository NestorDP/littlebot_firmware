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
 * @test UT-SP-001
 */
static void Test_UT_SP_001_DeinitNullInstance(void) {
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_INVALID_ARGUMENT, SerialPort_Deinit(NULL));
}

/**
 * @brief Reject a NULL operations table in both lifecycle states.
 * @test UT-SP-002, UT-SP-022
 */
static void Test_UT_SP_002_NullOperations(void) {
    const bool states[] = {false, true};

    for (size_t i = 0U; i < sizeof(states) / sizeof(states[0]); ++i) {
        SerialPortFixture fixture = {0};
        SerialPortFixture_SetUp(&fixture);
        if (states[i]) {
            TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, SerialPort_Init(&fixture.port));
        }
        fixture.port.ops = NULL;

        TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_INVALID_ARGUMENT, SerialPort_Deinit(&fixture.port));
        TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.deinit_calls);
        TEST_ASSERT_EQUAL_INT(states[i], fixture.port.initialized);
        TEST_ASSERT_NULL(fixture.port.ops);
        TEST_ASSERT_EQUAL_PTR(&fixture.context, fixture.port.context);
    }
}

/**
 * @brief Reject each missing mandatory callback without dispatch.
 * @test UT-SP-002, UT-SP-022
 */
static void Test_UT_SP_002_MissingCallbacks(void) {
    const bool states[] = {false, true};

    for (size_t i = 0U; i < sizeof(states) / sizeof(states[0]); ++i) {
        SerialPortFixture fixture = {0};
        SerialPortFixture_SetUp(&fixture);
        if (states[i]) {
            TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, SerialPort_Init(&fixture.port));
        }
        const SerialPortOps *original_ops = fixture.port.ops;
        SerialPortOps invalid_ops = *original_ops;
        fixture.port.ops = &invalid_ops;

        for (size_t j = 0U; j < 4U; ++j) {
            invalid_ops = *original_ops;
            switch (j) {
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
                    TEST_FAIL_MESSAGE("Invalid callback index");
                    break;
            }
            TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_INVALID_ARGUMENT,
                                  SerialPort_Deinit(&fixture.port));
            TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.deinit_calls);
            TEST_ASSERT_EQUAL_INT(states[i], fixture.port.initialized);
            TEST_ASSERT_EQUAL_PTR(&invalid_ops, fixture.port.ops);
            TEST_ASSERT_EQUAL_PTR(&fixture.context, fixture.port.context);
        }
    }
}

/**
 * @brief Reject deinitialization of a bound inactive instance.
 * @test UT-SP-018
 */
static void Test_UT_SP_018_NotInitialized(void) {
    SerialPortFixture fixture = {0};
    SerialPortFixture_SetUp(&fixture);
    const SerialPortOps *previous_ops = fixture.port.ops;

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_NOT_INITIALIZED, SerialPort_Deinit(&fixture.port));
    TEST_ASSERT_EQUAL_UINT64(0U, fixture.context.deinit_calls);
    TEST_ASSERT_FALSE(fixture.port.initialized);
    TEST_ASSERT_EQUAL_PTR(previous_ops, fixture.port.ops);
    TEST_ASSERT_EQUAL_PTR(&fixture.context, fixture.port.context);
}

/**
 * @brief Deactivate an active instance while preserving its binding.
 * @test UT-SP-019
 */
static void Test_UT_SP_019_DeinitializeSuccess(void) {
    SerialPortFixture fixture = {0};
    SerialPortFixture_SetUpActive(&fixture);
    const SerialPortOps *previous_ops = fixture.port.ops;

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, SerialPort_Deinit(&fixture.port));
    TEST_ASSERT_EQUAL_UINT64(1U, fixture.context.deinit_calls);
    TEST_ASSERT_FALSE(fixture.port.initialized);
    TEST_ASSERT_EQUAL_PTR(previous_ops, fixture.port.ops);
    TEST_ASSERT_EQUAL_PTR(&fixture.context, fixture.port.context);
}

/**
 * @brief Verify failure propagation and preservation of active binding.
 * @param expected_status Configured backend failure status.
 */
static void VerifyDeinitFailure(SerialPortStatus expected_status) {
    SerialPortFixture fixture = {0};
    SerialPortFixture_SetUpActive(&fixture);
    const SerialPortOps *previous_ops = fixture.port.ops;
    fixture.context.deinit_status = expected_status;

    TEST_ASSERT_EQUAL_INT(expected_status, SerialPort_Deinit(&fixture.port));
    TEST_ASSERT_EQUAL_UINT64(1U, fixture.context.deinit_calls);
    TEST_ASSERT_TRUE(fixture.port.initialized);
    TEST_ASSERT_EQUAL_PTR(previous_ops, fixture.port.ops);
    TEST_ASSERT_EQUAL_PTR(&fixture.context, fixture.port.context);
}

/**
 * @brief Preserve active state when the backend is busy.
 * @test UT-SP-020
 */
static void Test_UT_SP_020_BackendBusy(void) {
    VerifyDeinitFailure(SERIAL_PORT_ERROR_BUSY);
}

/**
 * @brief Preserve active state on backend IO error.
 * @test UT-SP-020
 */
static void Test_UT_SP_020_BackendIoError(void) {
    VerifyDeinitFailure(SERIAL_PORT_ERROR_IO);
}

/**
 * @brief Propagate backend argument error without changing state.
 * @test UT-SP-032
 */
static void Test_UT_SP_032_BackendInvalidArgument(void) {
    VerifyDeinitFailure(SERIAL_PORT_ERROR_INVALID_ARGUMENT);
}

/**
 * @brief Verify successful retry after each permitted backend failure.
 * @test UT-SP-032
 * @note BUSY retry also supports UT-SP-026, completed in the lifecycle suite.
 */
static void Test_UT_SP_032_RetryAfterFailure(void) {
    const SerialPortStatus statuses[] = {
        SERIAL_PORT_ERROR_INVALID_ARGUMENT,
        SERIAL_PORT_ERROR_IO,
        SERIAL_PORT_ERROR_BUSY
    };

    for (size_t i = 0U; i < sizeof(statuses) / sizeof(statuses[0]); ++i) {
        SerialPortFixture fixture = {0};
        SerialPortFixture_SetUpActive(&fixture);
        const SerialPortOps *previous_ops = fixture.port.ops;
        fixture.context.deinit_status = statuses[i];

        TEST_ASSERT_EQUAL_INT(statuses[i], SerialPort_Deinit(&fixture.port));
        TEST_ASSERT_EQUAL_UINT64(1U, fixture.context.deinit_calls);
        TEST_ASSERT_TRUE(fixture.port.initialized);
        TEST_ASSERT_EQUAL_PTR(previous_ops, fixture.port.ops);
        TEST_ASSERT_EQUAL_PTR(&fixture.context, fixture.port.context);

        fixture.context.deinit_status = SERIAL_PORT_OK;

        TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, SerialPort_Deinit(&fixture.port));
        TEST_ASSERT_EQUAL_UINT64(2U, fixture.context.deinit_calls);
        TEST_ASSERT_FALSE(fixture.port.initialized);
        TEST_ASSERT_EQUAL_PTR(previous_ops, fixture.port.ops);
        TEST_ASSERT_EQUAL_PTR(&fixture.context, fixture.port.context);
    }
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(Test_UT_SP_001_DeinitNullInstance);
    RUN_TEST(Test_UT_SP_002_NullOperations);
    RUN_TEST(Test_UT_SP_002_MissingCallbacks);
    RUN_TEST(Test_UT_SP_018_NotInitialized);
    RUN_TEST(Test_UT_SP_019_DeinitializeSuccess);
    RUN_TEST(Test_UT_SP_020_BackendBusy);
    RUN_TEST(Test_UT_SP_020_BackendIoError);
    RUN_TEST(Test_UT_SP_032_BackendInvalidArgument);
    RUN_TEST(Test_UT_SP_032_RetryAfterFailure);

    return UNITY_END();
}
