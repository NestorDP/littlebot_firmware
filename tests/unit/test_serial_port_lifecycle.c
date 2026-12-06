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

static void VerifyState(const SerialPortFixture *fixture,
                        const SerialPortOps *ops,
                        bool active,
                        size_t init_calls,
                        size_t read_calls,
                        size_t write_calls,
                        size_t deinit_calls) {
    TEST_ASSERT_EQUAL_INT(active, fixture->port.initialized);
    TEST_ASSERT_EQUAL_PTR(ops, fixture->port.ops);
    TEST_ASSERT_EQUAL_PTR(&fixture->context, fixture->port.context);
    TEST_ASSERT_EQUAL_UINT64(init_calls, fixture->context.init_calls);
    TEST_ASSERT_EQUAL_UINT64(read_calls, fixture->context.read_calls);
    TEST_ASSERT_EQUAL_UINT64(write_calls, fixture->context.write_calls);
    TEST_ASSERT_EQUAL_UINT64(deinit_calls, fixture->context.deinit_calls);
}

/**
 * @brief Verify reinitialization without rebinding.
 * @test UT-SP-021
 */
static void Test_UT_SP_021_Reinitialization(void) {
    SerialPortFixture fixture = {0};
    SerialPortFixture_SetUp(&fixture);
    const SerialPortOps *ops = fixture.port.ops;

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, SerialPort_Init(&fixture.port));
    VerifyState(&fixture, ops, true, 1U, 0U, 0U, 0U);
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, SerialPort_Deinit(&fixture.port));
    VerifyState(&fixture, ops, false, 1U, 0U, 0U, 1U);
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, SerialPort_Init(&fixture.port));
    VerifyState(&fixture, ops, true, 2U, 0U, 0U, 1U);
}

/**
 * @brief Verify independent lifecycle, data and dispatch for two instances.
 * @test UT-SP-023
 */
static void Test_UT_SP_023_IndependentInstances(void) {
    SerialPortFixture a = {0};
    SerialPortFixture b = {0};
    const uint8_t data_a[] = {0x11U, 0x12U};
    const uint8_t data_b[] = {0x21U, 0x22U};
    uint8_t buffer[2] = {0};
    size_t count = SIZE_MAX;

    SerialPortFixture_SetUp(&a);
    SerialPortFixture_SetUp(&b);
    const SerialPortOps *ops_a = a.port.ops;
    const SerialPortOps *ops_b = b.port.ops;
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, MockSerialBackend_LoadRx(&a.context, data_a, sizeof(data_a)));
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, MockSerialBackend_LoadRx(&b.context, data_b, sizeof(data_b)));

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, SerialPort_Init(&a.port));
    VerifyState(&a, ops_a, true, 1U, 0U, 0U, 0U);
    VerifyState(&b, ops_b, false, 0U, 0U, 0U, 0U);
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, SerialPort_Init(&b.port));
    VerifyState(&b, ops_b, true, 1U, 0U, 0U, 0U);

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, SerialPort_Read(&a.port, buffer, sizeof(buffer), &count));
    TEST_ASSERT_EQUAL_UINT64(sizeof(data_a), count);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(data_a, buffer, sizeof(data_a));
    TEST_ASSERT_EQUAL_UINT64(sizeof(data_a), a.context.rx_offset);
    TEST_ASSERT_EQUAL_UINT64(0U, b.context.rx_offset);
    VerifyState(&b, ops_b, true, 1U, 0U, 0U, 0U);

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, SerialPort_Read(&b.port, buffer, sizeof(buffer), &count));
    TEST_ASSERT_EQUAL_UINT64(sizeof(data_b), count);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(data_b, buffer, sizeof(data_b));
    TEST_ASSERT_EQUAL_UINT64(sizeof(data_b), b.context.rx_offset);

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, SerialPort_Write(&a.port, data_a, sizeof(data_a), &count));
    TEST_ASSERT_EQUAL_UINT64(sizeof(data_a), count);
    TEST_ASSERT_EQUAL_UINT64(0U, b.context.tx_length);
    VerifyState(&b, ops_b, true, 1U, 1U, 0U, 0U);
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, SerialPort_Write(&b.port, data_b, sizeof(data_b), &count));
    TEST_ASSERT_EQUAL_UINT64(sizeof(data_b), count);
    TEST_ASSERT_EQUAL_UINT64(sizeof(data_a), a.context.tx_length);
    TEST_ASSERT_EQUAL_UINT64(sizeof(data_b), b.context.tx_length);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(data_a, a.context.tx_buffer, sizeof(data_a));
    TEST_ASSERT_EQUAL_UINT8_ARRAY(data_b, b.context.tx_buffer, sizeof(data_b));

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, SerialPort_Deinit(&a.port));
    VerifyState(&a, ops_a, false, 1U, 1U, 1U, 1U);
    VerifyState(&b, ops_b, true, 1U, 1U, 1U, 0U);
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, SerialPort_Deinit(&b.port));
    VerifyState(&b, ops_b, false, 1U, 1U, 1U, 1U);
}

/**
 * @brief Reconstruct a byte stream through successive partial reads.
 * @test UT-SP-024
 */
static void Test_UT_SP_024_SuccessivePartialReads(void) {
    SerialPortFixture fixture = {0};
    const uint8_t input[] = {0x00U, 0x5BU, 0xFFU, 0x5DU, 0x0AU};
    const size_t expected_counts[] = {2U, 2U, 1U};
    uint8_t buffer[sizeof(input)] = {0};
    size_t offset = 0U;

    SerialPortFixture_SetUpActive(&fixture);
    const SerialPortOps *ops = fixture.port.ops;
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, MockSerialBackend_LoadRx(&fixture.context, input, sizeof(input)));
    fixture.context.read_limit = 2U;

    for (size_t i = 0U; i < sizeof(expected_counts) / sizeof(expected_counts[0]); ++i) {
        size_t count = SIZE_MAX;
        TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK,
                              SerialPort_Read(&fixture.port, &buffer[offset], sizeof(buffer) - offset, &count));
        TEST_ASSERT_EQUAL_UINT64(expected_counts[i], count);
        offset += count;
        TEST_ASSERT_EQUAL_UINT64(offset, fixture.context.rx_offset);
        TEST_ASSERT_EQUAL_UINT8_ARRAY(input, buffer, offset);
        VerifyState(&fixture, ops, true, 1U, i + 1U, 0U, 0U);
    }
    TEST_ASSERT_EQUAL_UINT64(sizeof(input), offset);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(input, buffer, sizeof(input));
}

/**
 * @brief Reconstruct a byte stream through successive partial writes.
 * @test UT-SP-024
 */
static void Test_UT_SP_024_SuccessivePartialWrites(void) {
    SerialPortFixture fixture = {0};
    const uint8_t input[] = {0x00U, 0x5BU, 0xFFU, 0x5DU, 0x0AU};
    const size_t expected_counts[] = {2U, 2U, 1U};
    size_t offset = 0U;

    SerialPortFixture_SetUpActive(&fixture);
    const SerialPortOps *ops = fixture.port.ops;
    fixture.context.write_limit = 2U;

    for (size_t i = 0U; i < sizeof(expected_counts) / sizeof(expected_counts[0]); ++i) {
        size_t count = SIZE_MAX;
        TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK,
                              SerialPort_Write(&fixture.port, &input[offset], sizeof(input) - offset, &count));
        TEST_ASSERT_EQUAL_UINT64(expected_counts[i], count);
        offset += count;
        TEST_ASSERT_EQUAL_UINT64(offset, fixture.context.tx_length);
        TEST_ASSERT_EQUAL_UINT8_ARRAY(input, fixture.context.tx_buffer, offset);
        VerifyState(&fixture, ops, true, 1U, 0U, i + 1U, 0U);
    }
    TEST_ASSERT_EQUAL_UINT64(sizeof(input), offset);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(input, fixture.context.tx_buffer, sizeof(input));
}

/**
 * @brief Verify BUSY deinitialization recovery and reinitialization.
 * @test UT-SP-026
 */
static void Test_UT_SP_026_RecoveryAfterBusy(void) {
    SerialPortFixture fixture = {0};
    SerialPortFixture_SetUpActive(&fixture);
    const SerialPortOps *ops = fixture.port.ops;
    fixture.context.deinit_status = SERIAL_PORT_ERROR_BUSY;

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_BUSY, SerialPort_Deinit(&fixture.port));
    VerifyState(&fixture, ops, true, 1U, 0U, 0U, 1U);
    fixture.context.deinit_status = SERIAL_PORT_OK;
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, SerialPort_Deinit(&fixture.port));
    VerifyState(&fixture, ops, false, 1U, 0U, 0U, 2U);
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, SerialPort_Init(&fixture.port));
    VerifyState(&fixture, ops, true, 2U, 0U, 0U, 2U);
}

static void VerifyUnbound(const SerialPort *port) {
    TEST_ASSERT_NULL(port->ops);
    TEST_ASSERT_NULL(port->context);
    TEST_ASSERT_FALSE(port->initialized);
}

/**
 * @brief Reject every public operation on an unbound instance.
 * @test UT-SP-027
 */
static void Test_UT_SP_027_UnboundInstance(void) {
    SerialPort port = {0};
    uint8_t buffer = 0xA5U;
    const uint8_t input = 0x11U;
    size_t count = SIZE_MAX;

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_INVALID_ARGUMENT, SerialPort_Init(&port));
    VerifyUnbound(&port);
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_INVALID_ARGUMENT, SerialPort_Read(&port, &buffer, 1U, &count));
    TEST_ASSERT_EQUAL_UINT64(0U, count);
    TEST_ASSERT_EQUAL_UINT8(0xA5U, buffer);
    VerifyUnbound(&port);
    count = SIZE_MAX;
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_INVALID_ARGUMENT, SerialPort_Write(&port, &input, 1U, &count));
    TEST_ASSERT_EQUAL_UINT64(0U, count);
    VerifyUnbound(&port);
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_INVALID_ARGUMENT, SerialPort_Deinit(&port));
    VerifyUnbound(&port);
}

/**
 * @brief Verify the complete lifecycle sequence and callback deltas.
 * @test UT-SP-028
 */
static void Test_UT_SP_028_CompleteLifecycle(void) {
    SerialPortFixture fixture = {0};
    const uint8_t input[] = {0x00U, 0xFFU};
    uint8_t buffer[sizeof(input)] = {0};
    size_t count = SIZE_MAX;
    SerialPortFixture_SetUp(&fixture);
    const SerialPortOps *ops = fixture.port.ops;
    VerifyState(&fixture, ops, false, 0U, 0U, 0U, 0U);

    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, SerialPort_Init(&fixture.port));
    VerifyState(&fixture, ops, true, 1U, 0U, 0U, 0U);
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_ALREADY_INITIALIZED, SerialPort_Init(&fixture.port));
    VerifyState(&fixture, ops, true, 1U, 0U, 0U, 0U);
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, MockSerialBackend_LoadRx(&fixture.context, input, sizeof(input)));
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, SerialPort_Read(&fixture.port, buffer, sizeof(buffer), &count));
    TEST_ASSERT_EQUAL_UINT64(sizeof(input), count);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(input, buffer, sizeof(input));
    VerifyState(&fixture, ops, true, 1U, 1U, 0U, 0U);
    count = SIZE_MAX;
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, SerialPort_Write(&fixture.port, buffer, sizeof(buffer), &count));
    TEST_ASSERT_EQUAL_UINT64(sizeof(input), count);
    TEST_ASSERT_EQUAL_UINT64(sizeof(input), fixture.context.tx_length);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(input, fixture.context.tx_buffer, sizeof(input));
    VerifyState(&fixture, ops, true, 1U, 1U, 1U, 0U);
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, SerialPort_Deinit(&fixture.port));
    VerifyState(&fixture, ops, false, 1U, 1U, 1U, 1U);
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_ERROR_NOT_INITIALIZED, SerialPort_Deinit(&fixture.port));
    VerifyState(&fixture, ops, false, 1U, 1U, 1U, 1U);
    TEST_ASSERT_EQUAL_INT(SERIAL_PORT_OK, SerialPort_Init(&fixture.port));
    VerifyState(&fixture, ops, true, 2U, 1U, 1U, 1U);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(Test_UT_SP_021_Reinitialization);
    RUN_TEST(Test_UT_SP_023_IndependentInstances);
    RUN_TEST(Test_UT_SP_024_SuccessivePartialReads);
    RUN_TEST(Test_UT_SP_024_SuccessivePartialWrites);
    RUN_TEST(Test_UT_SP_026_RecoveryAfterBusy);
    RUN_TEST(Test_UT_SP_027_UnboundInstance);
    RUN_TEST(Test_UT_SP_028_CompleteLifecycle);
    return UNITY_END();
}
