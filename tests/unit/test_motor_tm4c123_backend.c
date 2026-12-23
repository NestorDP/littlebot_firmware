#include <math.h>
#include <stdint.h>
#include "unity.h"
#include "mock_encoder_dependency.h"
#include "littlebot_hal/hardware_driver/motor_tm4c123_tivaware.h"
#include "mock_pwm_dependency.h"
#include "driverlib/gpio.h"
#include "inc/hw_memmap.h"

#define M_OK MOTOR_TM4C123_OK
#define M_ARG MOTOR_TM4C123_ERROR_INVALID_ARGUMENT
#define M_UNINIT MOTOR_TM4C123_ERROR_NOT_INITIALIZED
#define M_PWM MOTOR_TM4C123_ERROR_PWM
#define M_IO MOTOR_TM4C123_ERROR_IO
#define M_FAULT MOTOR_TM4C123_ERROR_FAULTED
#define M_BUSY MOTOR_TM4C123_ERROR_BUSY
#define M_REV MOTOR_TM4C123_ERROR_REVERSAL_REQUIRED
#define M_DUP MOTOR_TM4C123_ERROR_ALREADY_INITIALIZED
#define STATUS(expected, call) TEST_ASSERT_EQUAL_INT((expected), (call))
#define MASK ((uint32_t)(GPIO_PIN_2 | GPIO_PIN_3))
#define UNUSED_PIN ((uint32_t)GPIO_PIN_1)

static PwmTm4c123 pwm;
static MotorTm4c123 motors[MOTOR_SIDE_COUNT];
static MotorTm4c123 rival;
static EncoderTm4c123 encoders[MOTOR_SIDE_COUNT];

static PwmTm4c123Channel Channel(MotorSide side) {
    return side == MOTOR_SIDE_LEFT ? PWM_TM4C123_CHANNEL_2 : PWM_TM4C123_CHANNEL_3;
}

static MockGpioPort *Port(MotorSide side) {
    return side == MOTOR_SIDE_LEFT ? &mock.port_d : &mock.port_e;
}

static uint32_t Base(MotorSide side) {
    return side == MOTOR_SIDE_LEFT ? GPIO_PORTD_BASE : GPIO_PORTE_BASE;
}

static MotorTm4c123Config Config(MotorSide side) {
    return (MotorTm4c123Config){.pwm = &pwm, .side = side, .encoder = &encoders[side]};
}

static void Init(MotorSide side) {
    const MotorTm4c123Config config = Config(side);
    STATUS(M_OK, MotorTm4c123_Init(&motors[side], &config));
    EncoderTm4c123Sample sample;
    STATUS(M_OK, MotorTm4c123_Sample(&motors[side], 1000U, &sample));
}

static void CheckCommand(MotorSide side, float effort) {
    const PwmTm4c123Channel channel = Channel(side);
    float actual = -2.0F;
    STATUS(M_OK, MotorTm4c123_GetEffort(&motors[side], &actual));
    TEST_ASSERT_TRUE(actual == effort);
    TEST_ASSERT_TRUE(pwm.duty_cycle[channel] == fabsf(effort));
    TEST_ASSERT_EQUAL_INT(effort != 0.0F, pwm.channel_enabled[channel]);
    TEST_ASSERT_EQUAL_HEX32(effort > 0.0F ? GPIO_PIN_3 :
                            effort < 0.0F ? GPIO_PIN_2 : 0U, Port(side)->value & MASK);
    TEST_ASSERT_EQUAL_HEX32(UNUSED_PIN, Port(side)->value & UNUSED_PIN);
    TEST_ASSERT_EQUAL_HEX32(UNUSED_PIN, Port(side)->output & UNUSED_PIN);
}

static void Inject(MockEvent event, unsigned int skip, unsigned int times) {
    MockPwmDependency_Fail((MockPwmFailure){event, PWM_TM4C123_ERROR_IO, skip, times});
}

static void ExpectEvent(size_t index, MockEvent event, uint32_t arg) {
    TEST_ASSERT_TRUE(index < mock.count);
    TEST_ASSERT_EQUAL_INT(event, mock.log[index].event);
    TEST_ASSERT_EQUAL_UINT32(arg, mock.log[index].arg);
}

static void ExpectGpio(size_t index, MockEvent event, MotorSide side, uint32_t value) {
    ExpectEvent(index, event, MASK);
    TEST_ASSERT_EQUAL_HEX32(Base(side), mock.log[index].base);
    TEST_ASSERT_EQUAL_HEX32(value, mock.log[index].value);
}

static void CheckFault(MotorSide side) {
    const MotorTm4c123Config config = Config(side);
    float output = 7.0F;
    const size_t count = mock.count;
    STATUS(M_FAULT, MotorTm4c123_GetEffort(&motors[side], &output));
    TEST_ASSERT_TRUE(output == 7.0F);
    STATUS(M_FAULT, MotorTm4c123_SetEffort(&motors[side], 0.5F));
    STATUS(M_FAULT, MotorTm4c123_Stop(&motors[side]));
    STATUS(M_FAULT, MotorTm4c123_Init(&motors[side], &config));
    STATUS(M_BUSY, MotorTm4c123_Init(&rival, &config));
    STATUS(M_ARG, MotorTm4c123_SetEffort(&motors[side], NAN));
    STATUS(M_ARG, MotorTm4c123_GetEffort(&motors[side], NULL));
    TEST_ASSERT_EQUAL_UINT64(count, mock.count);
}

static void Restore(MotorSide side) {
    MockPwmDependency_ClearFailures();
    Port(side)->ready = true;
    Port(side)->ready_after = 0U;
    STATUS(M_OK, MotorTm4c123_Deinit(&motors[side]));
    Init(side);
    CheckCommand(side, 0.0F);
}

void setUp(void) {
    MockTivaware_Reset();
    MockEncoderDependency_Prepare(&encoders[MOTOR_SIDE_RIGHT], ENCODER_SIDE_RIGHT);
    MockEncoderDependency_Prepare(&encoders[MOTOR_SIDE_LEFT], ENCODER_SIDE_LEFT);
    MockPwmDependency_Reset(&pwm);
    motors[MOTOR_SIDE_LEFT] = (MotorTm4c123){0};
    motors[MOTOR_SIDE_RIGHT] = (MotorTm4c123){0};
    rival = (MotorTm4c123){0};
    mock.port_d.value = UNUSED_PIN;
    mock.port_d.output = UNUSED_PIN;
    mock.port_d.pwm = GPIO_PIN_0;
    mock.port_e.value = UNUSED_PIN;
    mock.port_e.output = UNUSED_PIN;
    mock.port_e.pwm = GPIO_PIN_0;
}

void tearDown(void) {
    MockPwmDependency_ClearFailures();
    mock.port_d.ready = true;
    mock.port_e.ready = true;
    mock.port_d.ready_after = 0U;
    mock.port_e.ready_after = 0U;
    mock.count = 0U;
    for (MotorSide side = MOTOR_SIDE_RIGHT; side < MOTOR_SIDE_COUNT; ++side) {
        if (motors[side].initialized || motors[side].faulted) {
            STATUS(M_OK, MotorTm4c123_Deinit(&motors[side]));
        }
    }
    if (rival.initialized || rival.faulted) {
        STATUS(M_OK, MotorTm4c123_Deinit(&rival));
    }
}

/* UT-MOTOR-001 */
static void TestInitializationOwnership(void) {
    for (unsigned int order = 0U; order < 2U; ++order) {
        const MotorSide first = order == 0U ? MOTOR_SIDE_LEFT : MOTOR_SIDE_RIGHT;
        const MotorSide second = first == MOTOR_SIDE_LEFT ? MOTOR_SIDE_RIGHT : MOTOR_SIDE_LEFT;
        Init(first);
        Init(second);
        CheckCommand(first, 0.0F);
        CheckCommand(second, 0.0F);
        MotorTm4c123Config config = Config(first);
        mock.count = 0U;
        STATUS(M_DUP, MotorTm4c123_Init(&motors[first], &config));
        STATUS(M_BUSY, MotorTm4c123_Init(&rival, &config));
        TEST_ASSERT_EQUAL_UINT64(0U, mock.count);
        STATUS(M_OK, MotorTm4c123_Deinit(&motors[first]));
        STATUS(M_OK, MotorTm4c123_Init(&rival, &config));
        STATUS(M_OK, MotorTm4c123_Deinit(&rival));
        STATUS(M_OK, MotorTm4c123_Deinit(&motors[second]));
    }
}

/* UT-MOTOR-002 */
static void TestArguments(void) {
    MotorTm4c123 *m = &motors[MOTOR_SIDE_LEFT];
    MotorTm4c123Config config = Config(MOTOR_SIDE_LEFT);
    float output = 9.0F;
    STATUS(M_ARG, MotorTm4c123_Init(NULL, &config));
    STATUS(M_ARG, MotorTm4c123_Init(m, NULL));
    config.pwm = NULL;
    STATUS(M_ARG, MotorTm4c123_Init(m, &config));
    config.pwm = &pwm;
    config.side = MOTOR_SIDE_COUNT;
    STATUS(M_ARG, MotorTm4c123_Init(m, &config));
    STATUS(M_ARG, MotorTm4c123_SetEffort(NULL, 0.0F));
    STATUS(M_ARG, MotorTm4c123_SetEffort(m, 2.0F));
    STATUS(M_ARG, MotorTm4c123_GetEffort(NULL, &output));
    STATUS(M_ARG, MotorTm4c123_GetEffort(m, NULL));
    STATUS(M_ARG, MotorTm4c123_Stop(NULL));
    STATUS(M_ARG, MotorTm4c123_Deinit(NULL));
    STATUS(M_UNINIT, MotorTm4c123_SetEffort(m, 0.0F));
    STATUS(M_UNINIT, MotorTm4c123_GetEffort(m, &output));
    STATUS(M_UNINIT, MotorTm4c123_Stop(m));
    STATUS(M_UNINIT, MotorTm4c123_Deinit(m));
    TEST_ASSERT_TRUE(output == 9.0F);
    TEST_ASSERT_EQUAL_UINT64(0U, mock.count);
    Init(MOTOR_SIDE_LEFT);
    mock.count = 0U;
    STATUS(M_ARG, MotorTm4c123_Init(m, &config));
    STATUS(M_ARG, MotorTm4c123_GetEffort(m, NULL));
    STATUS(M_ARG, MotorTm4c123_SetEffort(m, -2.0F));
    TEST_ASSERT_EQUAL_UINT64(0U, mock.count);
}

/* UT-MOTOR-003: readiness boundary; no per-poll log entries. */
static void TestReadiness(void) {
    for (MotorSide side = MOTOR_SIDE_RIGHT; side < MOTOR_SIDE_COUNT; ++side) {
        MotorTm4c123Config config = Config(side);
        MockGpioPort *port = Port(side);
        port->ready = false;
        STATUS(M_IO, MotorTm4c123_Init(&motors[side], &config));
        TEST_ASSERT_EQUAL_UINT32(100000U, port->polls);
        TEST_ASSERT_EQUAL_HEX32(UNUSED_PIN, port->output);
        CheckFault(side);
        port->ready = true;
        STATUS(M_OK, MotorTm4c123_Deinit(&motors[side]));
        port->polls = 0U;
        port->ready_after = 99999U;
        Init(side);
        TEST_ASSERT_EQUAL_UINT32(100000U, port->polls);
        STATUS(M_OK, MotorTm4c123_Deinit(&motors[side]));
    }
}

/* UT-MOTOR-004, 005, 006, 007, 008, 014 */
static void TestSignedCommandsAndIsolation(void) {
    static const float commands[] = {-1.0F, -0.75F, -0.5F, -0.25F, 0.0F,
                                    0.25F, 0.5F, 0.75F, 1.0F};
    Init(MOTOR_SIDE_LEFT);
    Init(MOTOR_SIDE_RIGHT);
    for (MotorSide side = MOTOR_SIDE_RIGHT; side < MOTOR_SIDE_COUNT; ++side) {
        const MotorSide peer = side == MOTOR_SIDE_LEFT ? MOTOR_SIDE_RIGHT : MOTOR_SIDE_LEFT;
        STATUS(M_OK, MotorTm4c123_Stop(&motors[peer]));
        STATUS(M_OK, MotorTm4c123_Stop(&motors[side]));
        STATUS(M_OK, MotorTm4c123_SetEffort(&motors[peer], 0.375F));
        TEST_ASSERT_EQUAL_HEX32(MASK | UNUSED_PIN, Port(side)->output);
        TEST_ASSERT_EQUAL_HEX32(GPIO_PIN_0, Port(side)->pwm);
        for (size_t i = 0U; i < sizeof(commands)/sizeof(commands[0]); ++i) {
            mock.count = 0U;
            STATUS(M_OK, MotorTm4c123_SetEffort(&motors[side], commands[i]));
            CheckCommand(side, commands[i]);
            CheckCommand(peer, 0.375F);
            if (commands[i] != 0.0F) {
                const size_t count = mock.count;
                STATUS(M_REV, MotorTm4c123_SetEffort(&motors[side], -commands[i]));
                TEST_ASSERT_EQUAL_UINT64(count, mock.count);
                CheckCommand(side, commands[i]);
                STATUS(M_OK, MotorTm4c123_SetEffort(&motors[side], commands[i]));
            }
        }
        STATUS(M_OK, MotorTm4c123_Stop(&motors[side]));
        STATUS(M_OK, MotorTm4c123_Stop(&motors[side]));
        CheckCommand(side, 0.0F);
        CheckCommand(peer, 0.375F);
    }
}

/* UT-MOTOR-010: shared abstract PWM and GPIO timeline. */
static void TestOrdering(void) {
    for (MotorSide side = MOTOR_SIDE_RIGHT; side < MOTOR_SIDE_COUNT; ++side) {
        const PwmTm4c123Channel channel = Channel(side);
        mock.count = 0U;
        Init(side);
        ExpectEvent(0U, MOCK_PWM_GET, channel);
        ExpectEvent(1U, MOCK_PWM_DISABLE, channel);
        ExpectEvent(2U, MOCK_PWM_SET, channel);
        TEST_ASSERT_TRUE(mock.log[2].duty == 0.0F);
        ExpectGpio(4U, MOCK_GPIO_WRITE, side, 0U);
        ExpectGpio(5U, MOCK_GPIO_OUTPUT, side, 0U);
        ExpectGpio(6U, MOCK_GPIO_WRITE, side, 0U);
        mock.count = 0U;
        STATUS(M_OK, MotorTm4c123_SetEffort(&motors[side], 0.5F));
        ExpectEvent(0U, MOCK_PWM_DISABLE, channel);
        ExpectGpio(1U, MOCK_GPIO_WRITE, side, GPIO_PIN_3);
        ExpectEvent(2U, MOCK_PWM_SET, channel);
        TEST_ASSERT_TRUE(mock.log[2].duty == 0.5F);
        ExpectEvent(3U, MOCK_PWM_ENABLE, channel);
        mock.count = 0U;
        STATUS(M_OK, MotorTm4c123_SetEffort(&motors[side], 0.75F));
        ExpectEvent(0U, MOCK_PWM_SET, channel);
        ExpectEvent(1U, MOCK_PWM_ENABLE, channel);
        TEST_ASSERT_EQUAL_UINT64(2U, mock.count);
        mock.count = 0U;
        STATUS(M_OK, MotorTm4c123_Stop(&motors[side]));
        ExpectEvent(0U, MOCK_PWM_DISABLE, channel);
        ExpectGpio(1U, MOCK_GPIO_WRITE, side, 0U);
        ExpectEvent(2U, MOCK_PWM_SET, channel);
        mock.count = 0U;
        STATUS(M_OK, MotorTm4c123_SetEffort(&motors[side], -0.25F));
        ExpectEvent(0U, MOCK_PWM_DISABLE, channel);
        ExpectGpio(1U, MOCK_GPIO_WRITE, side, GPIO_PIN_2);
        ExpectEvent(2U, MOCK_PWM_SET, channel);
        ExpectEvent(3U, MOCK_PWM_ENABLE, channel);
        mock.count = 0U;
        STATUS(M_OK, MotorTm4c123_Deinit(&motors[side]));
        ExpectEvent(0U, MOCK_PWM_DISABLE, channel);
        ExpectGpio(1U, MOCK_GPIO_WRITE, side, 0U);
        ExpectEvent(2U, MOCK_PWM_SET, channel);
    }
}

/* UT-MOTOR-011 */
static void TestFloatBoundaries(void) {
    const float valid[] = {0.0F, -0.0F, 1.0F, -1.0F, nextafterf(1.0F, 0.0F),
                           nextafterf(-1.0F, 0.0F), nextafterf(0.0F, 1.0F),
                           nextafterf(0.0F, -1.0F)};
    const float invalid[] = {NAN, INFINITY, -INFINITY, nextafterf(1.0F, INFINITY),
                             nextafterf(-1.0F, -INFINITY)};
    for (MotorSide side = MOTOR_SIDE_RIGHT; side < MOTOR_SIDE_COUNT; ++side) {
        Init(side);
        for (size_t i = 0U; i < sizeof(valid)/sizeof(valid[0]); ++i) {
            mock.count = 0U;
            STATUS(M_OK, MotorTm4c123_Stop(&motors[side]));
            STATUS(M_OK, MotorTm4c123_SetEffort(&motors[side], valid[i]));
            CheckCommand(side, valid[i]);
            if (valid[i] != 0.0F) {
                STATUS(M_REV, MotorTm4c123_SetEffort(&motors[side], -valid[i]));
            }
            for (size_t j = 0U; j < sizeof(invalid)/sizeof(invalid[0]); ++j) {
                const size_t count = mock.count;
                STATUS(M_ARG, MotorTm4c123_SetEffort(&motors[side], invalid[j]));
                TEST_ASSERT_EQUAL_UINT64(count, mock.count);
                CheckCommand(side, valid[i]);
            }
        }
    }
}

/* UT-MOTOR-013 / 003: before and after reservation, both sides. */
static void TestInitFailures(void) {
    const MockEvent events[] = {MOCK_PWM_GET, MOCK_PWM_DISABLE, MOCK_PWM_SET};
    for (MotorSide side = MOTOR_SIDE_RIGHT; side < MOTOR_SIDE_COUNT; ++side) {
        const MotorTm4c123Config config = Config(side);
        for (size_t i = 0U; i < sizeof(events)/sizeof(events[0]); ++i) {
            mock.count = 0U;
            Inject(events[i], 0U, 1U);
            STATUS(M_PWM, MotorTm4c123_Init(&motors[side], &config));
            TEST_ASSERT_FALSE(motors[side].initialized);
            if (events[i] == MOCK_PWM_GET) {
                TEST_ASSERT_EQUAL_UINT64(1U, mock.count);
                STATUS(M_OK, MotorTm4c123_Init(&rival, &config));
                STATUS(M_OK, MotorTm4c123_Deinit(&rival));
            } else {
                CheckFault(side);
                TEST_ASSERT_FALSE(motors[side].direction_configured);
                STATUS(M_OK, MotorTm4c123_Deinit(&motors[side]));
            }
            MockPwmDependency_ClearFailures();
        }
        Init(side);
        STATUS(M_OK, MotorTm4c123_Deinit(&motors[side]));
    }
}

/* UT-MOTOR-012 / 003: operation failures and cleanup paths. */
static void TestCommandFailures(void) {
    const MockEvent events[] = {MOCK_PWM_DISABLE, MOCK_PWM_SET, MOCK_PWM_ENABLE};
    for (MotorSide side = MOTOR_SIDE_RIGHT; side < MOTOR_SIDE_COUNT; ++side) {
        const MotorSide peer = side == MOTOR_SIDE_LEFT ? MOTOR_SIDE_RIGHT : MOTOR_SIDE_LEFT;
        Init(side);
        Init(peer);
        STATUS(M_OK, MotorTm4c123_SetEffort(&motors[peer], 0.25F));
        for (size_t i = 0U; i < sizeof(events)/sizeof(events[0]); ++i) {
            mock.count = 0U;
            Inject(events[i], 0U, 1U);
            STATUS(M_PWM, MotorTm4c123_SetEffort(&motors[side], 0.75F));
            CheckFault(side);
            CheckCommand(peer, 0.25F);
            TEST_ASSERT_FALSE(pwm.channel_enabled[Channel(side)]);
            for (size_t j = 0U; j < mock.count; ++j) {
                if (mock.log[j].event == MOCK_PWM_ENABLE) {
                    TEST_ASSERT_NOT_EQUAL(PWM_TM4C123_OK, mock.log[j].status);
                }
            }
            Restore(side);
        }
        STATUS(M_OK, MotorTm4c123_SetEffort(&motors[side], -0.5F));
        Inject(MOCK_PWM_SET, 0U, 1U);
        STATUS(M_PWM, MotorTm4c123_SetEffort(&motors[side], -0.75F));
        CheckFault(side);
        Restore(side);
        STATUS(M_OK, MotorTm4c123_SetEffort(&motors[side], 0.75F));
        Port(side)->ready = false;
        Inject(MOCK_PWM_SET, 0U, 1U);
        STATUS(M_IO, MotorTm4c123_SetEffort(&motors[side], 0.5F));
        CheckFault(side);
        TEST_ASSERT_FALSE(pwm.channel_enabled[Channel(side)]);
        TEST_ASSERT_EQUAL_HEX32(GPIO_PIN_3, Port(side)->value & MASK);
        Restore(side);
        STATUS(M_OK, MotorTm4c123_Deinit(&motors[side]));
        STATUS(M_OK, MotorTm4c123_Deinit(&motors[peer]));
    }
}

/* UT-MOTOR-009 / 012: stop and shutdown failure, retry only under modeled inhibit. */
static void TestStopAndDeinitFailures(void) {
    for (MotorSide side = MOTOR_SIDE_RIGHT; side < MOTOR_SIDE_COUNT; ++side) {
        Init(side);
        for (unsigned int mode = 0U; mode < 3U; ++mode) {
            STATUS(M_OK, MotorTm4c123_SetEffort(&motors[side], 0.5F));
            mock.count = 0U;
            if (mode == 0U) {
                Inject(MOCK_PWM_DISABLE, 0U, 3U);
            } else if (mode == 1U) {
                Inject(MOCK_PWM_SET, 0U, 3U);
            } else {
                Port(side)->ready = false;
            }
            const MotorTm4c123Status expected = mode == 2U ? M_IO : M_PWM;
            STATUS(expected, MotorTm4c123_Stop(&motors[side]));
            CheckFault(side);
            if (mode == 0U) {
                TEST_ASSERT_EQUAL_UINT64(2U, mock.count);
                TEST_ASSERT_TRUE(pwm.channel_enabled[Channel(side)]);
                TEST_ASSERT_EQUAL_HEX32(GPIO_PIN_3, Port(side)->value & MASK);
            }
            STATUS(expected, MotorTm4c123_Deinit(&motors[side]));
            CheckFault(side);
            Restore(side);
        }
        STATUS(M_OK, MotorTm4c123_Deinit(&motors[side]));
        STATUS(M_UNINIT, MotorTm4c123_Deinit(&motors[side]));
        STATUS(M_UNINIT, MotorTm4c123_Stop(&motors[side]));
    }
}

/* UT-MOTOR-014: deterministic bounded transition sequence. */
static void TestTransitionModel(void) {
    const float values[] = {-1.0F, -0.5F, 0.0F, 0.5F, 1.0F};
    uint32_t seed = UINT32_C(0x1738759);
    for (MotorSide side = MOTOR_SIDE_RIGHT; side < MOTOR_SIDE_COUNT; ++side) {
        float expected = 0.0F;
        Init(side);
        for (unsigned int i = 0U; i < 128U; ++i) {
            seed = seed * UINT32_C(1664525) + UINT32_C(1013904223);
            const float request = values[(seed >> 16U) % 5U];
            mock.count = 0U;
            if (expected * request < 0.0F) {
                STATUS(M_REV, MotorTm4c123_SetEffort(&motors[side], request));
                TEST_ASSERT_EQUAL_UINT64(0U, mock.count);
            } else {
                STATUS(M_OK, MotorTm4c123_SetEffort(&motors[side], request));
                expected = request;
            }
            CheckCommand(side, expected);
        }
    }
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(TestInitializationOwnership);
    RUN_TEST(TestArguments);
    RUN_TEST(TestReadiness);
    RUN_TEST(TestSignedCommandsAndIsolation);
    RUN_TEST(TestOrdering);
    RUN_TEST(TestFloatBoundaries);
    RUN_TEST(TestInitFailures);
    RUN_TEST(TestCommandFailures);
    RUN_TEST(TestStopAndDeinitFailures);
    RUN_TEST(TestTransitionModel);
    return UNITY_END();
}
