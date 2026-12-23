/* CT-MOTOR: link production Motor and production PWM, not mock_pwm_dependency. */
#include <math.h>
#include <stdint.h>
#include "unity.h"
#include "mock_encoder_dependency.h"
#include "littlebot_hal/hardware_driver/motor_tm4c123_tivaware.h"
#include "mock_tivaware.h"
#include "mock_hwreg.h"
#include "inc/hw_memmap.h"
#include "inc/hw_pwm.h"
#include "driverlib/gpio.h"
#include "driverlib/pwm.h"

#define M_OK MOTOR_TM4C123_OK
#define STATUS(expected, call) TEST_ASSERT_EQUAL_INT((expected), (call))
#define REG(offset) MockHwreg_Read(PWM0_BASE + (offset))
#define MASK ((uint32_t)(GPIO_PIN_2 | GPIO_PIN_3))
#define OTHER_GATE UINT32_C(0x01)

static PwmTm4c123 pwm;
static PwmTm4c123 other_pwm;
static MotorTm4c123 motors[MOTOR_SIDE_COUNT];
static MotorTm4c123 rival;
static EncoderTm4c123 encoders[MOTOR_SIDE_COUNT];

static PwmTm4c123Channel Channel(MotorSide side) {
    return side == MOTOR_SIDE_LEFT ? PWM_TM4C123_CHANNEL_2 : PWM_TM4C123_CHANNEL_3;
}

static uint32_t Gate(MotorSide side) {
    return side == MOTOR_SIDE_LEFT ? PWM_OUT_2_BIT : PWM_OUT_3_BIT;
}

static uint32_t Action(MotorSide side) {
    return side == MOTOR_SIDE_LEFT ? PWM_O_1_GENA : PWM_O_1_GENB;
}

static uint32_t Compare(MotorSide side) {
    return side == MOTOR_SIDE_LEFT ? PWM_O_1_CMPA : PWM_O_1_CMPB;
}

static uint32_t Normal(MotorSide side) {
    return side == MOTOR_SIDE_LEFT ? PWM_X_GENA_ACTCMPAU_ONE | PWM_X_GENA_ACTCMPAD_ZERO :
                                    PWM_X_GENB_ACTCMPBU_ONE | PWM_X_GENB_ACTCMPBD_ZERO;
}

static uint32_t ConstantLow(MotorSide side) {
    return side == MOTOR_SIDE_LEFT ? PWM_1_GENA_ACTZERO_ZERO | PWM_1_GENA_ACTLOAD_ZERO :
                                    PWM_1_GENB_ACTZERO_ZERO | PWM_1_GENB_ACTLOAD_ZERO;
}

static uint32_t ConstantHigh(MotorSide side) {
    return side == MOTOR_SIDE_LEFT ? PWM_1_GENA_ACTZERO_ONE | PWM_1_GENA_ACTLOAD_ONE :
                                    PWM_1_GENB_ACTZERO_ONE | PWM_1_GENB_ACTLOAD_ONE;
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

static void InitRoot(uint32_t ticks) {
    const PwmTm4c123Config config = {.period_ticks = ticks};
    STATUS(PWM_TM4C123_OK, PwmTm4c123_Init(&pwm, &config));
}

static void InitMotor(MotorSide side) {
    const MotorTm4c123Config config = Config(side);
    STATUS(M_OK, MotorTm4c123_Init(&motors[side], &config));
    EncoderTm4c123Sample sample;
    STATUS(M_OK, MotorTm4c123_Sample(&motors[side], 1000U, &sample));
}

static void InitBoth(uint32_t ticks) {
    InitRoot(ticks);
    InitMotor(MOTOR_SIDE_LEFT);
    InitMotor(MOTOR_SIDE_RIGHT);
}

static void StopAll(void) {
    mock.port_d.ready = true;
    mock.port_e.ready = true;
    mock.count = 0U;
    for (MotorSide side = MOTOR_SIDE_RIGHT; side < MOTOR_SIDE_COUNT; ++side) {
        if (motors[side].initialized || motors[side].faulted) {
            STATUS(M_OK, MotorTm4c123_Deinit(&motors[side]));
        }
    }
    if (rival.initialized || rival.faulted) {
        STATUS(M_OK, MotorTm4c123_Deinit(&rival));
    }
    if (pwm.initialized) {
        STATUS(PWM_TM4C123_OK, PwmTm4c123_Deinit(&pwm));
    }
    if (other_pwm.initialized) {
        STATUS(PWM_TM4C123_OK, PwmTm4c123_Deinit(&other_pwm));
    }
}

/* Independent oracle uses roundl, not the production double add-and-cast. */
static uint32_t HalfWidth(uint32_t period, float effort) {
    return (uint32_t)roundl((long double)(period / 2U) * fabsl((long double)effort));
}

static void CheckCommand(MotorSide side, uint32_t period, float effort) {
    float duty = -1.0F;
    float stored = -2.0F;
    STATUS(PWM_TM4C123_OK, PwmTm4c123_GetDutyCycle(&pwm, Channel(side), &duty));
    STATUS(M_OK, MotorTm4c123_GetEffort(&motors[side], &stored));
    TEST_ASSERT_TRUE(stored == effort);
    TEST_ASSERT_TRUE(duty == fabsf(effort));
    TEST_ASSERT_EQUAL_INT(effort != 0.0F, pwm.channel_enabled[Channel(side)]);
    const uint32_t half = HalfWidth(period, effort);
    const uint32_t load = period / 2U;
    TEST_ASSERT_EQUAL_UINT32(load, REG(PWM_O_1_LOAD));
    TEST_ASSERT_EQUAL_HEX32(half == 0U ? 0U : Gate(side), REG(PWM_O_ENABLE) & Gate(side));
    TEST_ASSERT_EQUAL_HEX32(half == 0U ? ConstantLow(side) :
                            half == load ? ConstantHigh(side) : Normal(side), REG(Action(side)));
    if (half > 0U && half < load) {
        TEST_ASSERT_EQUAL_UINT32(load - half, REG(Compare(side)));
    }
    TEST_ASSERT_TRUE(fabsl((long double)half - (long double)load *
                           fabsl((long double)effort)) <= 0.5L);
    TEST_ASSERT_EQUAL_HEX32(effort > 0.0F ? GPIO_PIN_3 :
                            effort < 0.0F ? GPIO_PIN_2 : 0U, Port(side)->value & MASK);
    TEST_ASSERT_EQUAL_HEX32(GPIO_PIN_1, Port(side)->value & GPIO_PIN_1);
    TEST_ASSERT_EQUAL_HEX32(OTHER_GATE, REG(PWM_O_ENABLE) & OTHER_GATE);
    TEST_ASSERT_TRUE((REG(PWM_O_1_CTL) & PWM_1_CTL_ENABLE) != 0U);
}

static size_t CountEvent(MockEvent event) {
    size_t total = 0U;
    for (size_t i = 0U; i < mock.count; ++i) {
        if (mock.log[i].event == event) {
            ++total;
        }
    }
    return total;
}

static void AssertNoRootMutation(void) {
    TEST_ASSERT_EQUAL_UINT64(0U, CountEvent(MOCK_STOP));
    TEST_ASSERT_EQUAL_UINT64(0U, CountEvent(MOCK_START));
    TEST_ASSERT_EQUAL_UINT64(0U, CountEvent(MOCK_PERIOD));
    TEST_ASSERT_EQUAL_UINT64(0U, CountEvent(MOCK_CONFIG));
}

void setUp(void) {
    MockTivaware_Reset();
    MockEncoderDependency_Prepare(&encoders[MOTOR_SIDE_RIGHT], ENCODER_SIDE_RIGHT);
    MockEncoderDependency_Prepare(&encoders[MOTOR_SIDE_LEFT], ENCODER_SIDE_LEFT);
    pwm = (PwmTm4c123){0};
    other_pwm = (PwmTm4c123){0};
    motors[MOTOR_SIDE_LEFT] = (MotorTm4c123){0};
    motors[MOTOR_SIDE_RIGHT] = (MotorTm4c123){0};
    rival = (MotorTm4c123){0};
    mock.port_d.value = GPIO_PIN_1;
    mock.port_e.value = GPIO_PIN_1;
    MockHwreg_Write(PWM0_BASE + PWM_O_ENABLE, OTHER_GATE);
}

void tearDown(void) {
    mock.gpio_ready = true;
    mock.pwm_ready = true;
    StopAll();
}

/* CT-MOTOR-001 and 008 */
static void TestSharedRootAndConflicts(void) {
    for (unsigned int order = 0U; order < 2U; ++order) {
        const MotorSide first = order == 0U ? MOTOR_SIDE_LEFT : MOTOR_SIDE_RIGHT;
        const MotorSide peer = first == MOTOR_SIDE_LEFT ? MOTOR_SIDE_RIGHT : MOTOR_SIDE_LEFT;
        mock.count = 0U;
        InitRoot(25000U);
        TEST_ASSERT_EQUAL_UINT64(1U, CountEvent(MOCK_START));
        TEST_ASSERT_EQUAL_UINT64(1U, CountEvent(MOCK_PERIOD));
        mock.count = 0U;
        InitMotor(first);
        InitMotor(peer);
        CheckCommand(first, 25000U, 0.0F);
        CheckCommand(peer, 25000U, 0.0F);
        AssertNoRootMutation();
        const MotorTm4c123Config config = Config(first);
        const PwmTm4c123Config root_config = {.period_ticks = 25000U};
        const size_t count = mock.count;
        STATUS(MOTOR_TM4C123_ERROR_BUSY, MotorTm4c123_Init(&rival, &config));
        STATUS(PWM_TM4C123_ERROR_BUSY, PwmTm4c123_Init(&other_pwm, &root_config));
        TEST_ASSERT_EQUAL_UINT64(count, mock.count);
        STATUS(M_OK, MotorTm4c123_Deinit(&motors[first]));
        STATUS(M_OK, MotorTm4c123_Init(&rival, &config));
        StopAll();
    }
}

/* CT-MOTOR-002 and 009 */
static void TestQuantization(void) {
    const uint32_t periods[] = {4U, 25000U, 131070U};
    for (size_t p = 0U; p < sizeof(periods)/sizeof(periods[0]); ++p) {
        const uint32_t period = periods[p];
        InitBoth(period);
        /* The first and last thresholds are not generally representable floats. */
        const float first = 1.0F / (float)period;
        const float last = 1.0F - first;
        const float duty[] = {0.0F, nextafterf(0.0F, 1.0F),
            nextafterf(first, 0.0F), first, nextafterf(first, 1.0F),
            0.25F, 0.5F, 0.75F, nextafterf(last, 0.0F), last,
            nextafterf(last, 1.0F), nextafterf(1.0F, 0.0F), 1.0F};
        for (MotorSide side = MOTOR_SIDE_RIGHT; side < MOTOR_SIDE_COUNT; ++side) {
            const MotorSide peer = side == MOTOR_SIDE_LEFT ? MOTOR_SIDE_RIGHT : MOTOR_SIDE_LEFT;
            STATUS(M_OK, MotorTm4c123_Stop(&motors[peer]));
            STATUS(M_OK, MotorTm4c123_SetEffort(&motors[peer], 0.375F));
            STATUS(M_OK, MotorTm4c123_Stop(&motors[side]));
            for (unsigned int sign = 0U; sign < 2U; ++sign) {
                for (size_t i = 0U; i < sizeof(duty)/sizeof(duty[0]); ++i) {
                    mock.count = 0U;
                    STATUS(M_OK, MotorTm4c123_Stop(&motors[side]));
                    const uint32_t peer_compare = REG(Compare(peer));
                    const uint32_t peer_action = REG(Action(peer));
                    const float request = sign == 0U ? duty[i] : -duty[i];
                    STATUS(M_OK, MotorTm4c123_SetEffort(&motors[side], request));
                    CheckCommand(side, period, request);
                    CheckCommand(peer, period, 0.375F);
                    TEST_ASSERT_EQUAL_HEX32(peer_compare, REG(Compare(peer)));
                    TEST_ASSERT_EQUAL_HEX32(peer_action, REG(Action(peer)));
                    AssertNoRootMutation();
                }
            }
        }
        StopAll();
    }
}

/* CT-MOTOR-003, 004, 005 */
static void TestIndependentLifecycle(void) {
    InitBoth(25000U);
    for (MotorSide side = MOTOR_SIDE_RIGHT; side < MOTOR_SIDE_COUNT; ++side) {
        const MotorSide peer = side == MOTOR_SIDE_LEFT ? MOTOR_SIDE_RIGHT : MOTOR_SIDE_LEFT;
        STATUS(M_OK, MotorTm4c123_Stop(&motors[peer]));
        STATUS(M_OK, MotorTm4c123_SetEffort(&motors[peer], -0.375F));
        STATUS(M_OK, MotorTm4c123_Stop(&motors[side]));
        STATUS(M_OK, MotorTm4c123_SetEffort(&motors[side], 0.25F));
        mock.count = 0U;
        STATUS(M_OK, MotorTm4c123_SetEffort(&motors[side], 1.0F));
        CheckCommand(side, 25000U, 1.0F);
        CheckCommand(peer, 25000U, -0.375F);
        const size_t n = mock.count;
        STATUS(MOTOR_TM4C123_ERROR_REVERSAL_REQUIRED, MotorTm4c123_SetEffort(&motors[side], -0.5F));
        TEST_ASSERT_EQUAL_UINT64(n, mock.count);
        STATUS(M_OK, MotorTm4c123_Stop(&motors[side]));
        STATUS(M_OK, MotorTm4c123_Stop(&motors[side]));
        CheckCommand(side, 25000U, 0.0F);
        STATUS(M_OK, MotorTm4c123_SetEffort(&motors[side], -0.5F));
        CheckCommand(side, 25000U, -0.5F);
        STATUS(M_OK, MotorTm4c123_Deinit(&motors[side]));
        CheckCommand(peer, 25000U, -0.375F);
        AssertNoRootMutation();
        InitMotor(side);
        CheckCommand(side, 25000U, 0.0F);
    }
    StopAll();
    TEST_ASSERT_EQUAL_HEX32(OTHER_GATE, REG(PWM_O_ENABLE));
    TEST_ASSERT_EQUAL_HEX32(0U, REG(PWM_O_1_CTL) & PWM_1_CTL_ENABLE);
    InitBoth(4U);
    CheckCommand(MOTOR_SIDE_LEFT, 4U, 0.0F);
    CheckCommand(MOTOR_SIDE_RIGHT, 4U, 0.0F);
}

/* CT-MOTOR-006: reachable root initialization and Motor GPIO errors. */
static void TestReachableFailures(void) {
    const PwmTm4c123Config cfg = {.period_ticks = 25000U};
    const MotorTm4c123Config cfg_left = Config(MOTOR_SIDE_LEFT);
    mock.pwm_ready = false;
    STATUS(PWM_TM4C123_ERROR_IO, PwmTm4c123_Init(&pwm, &cfg));
    STATUS(MOTOR_TM4C123_ERROR_PWM, MotorTm4c123_Init(&motors[MOTOR_SIDE_LEFT], &cfg_left));
    TEST_ASSERT_FALSE(motors[MOTOR_SIDE_LEFT].faulted);
    TEST_ASSERT_EQUAL_UINT32(0U, mock.port_d.enables);
    mock.pwm_ready = true;
    mock.bad_period = true;
    STATUS(PWM_TM4C123_ERROR_IO, PwmTm4c123_Init(&pwm, &cfg));
    mock.bad_period = false;
    InitRoot(25000U);
    InitMotor(MOTOR_SIDE_RIGHT);
    STATUS(M_OK, MotorTm4c123_SetEffort(&motors[MOTOR_SIDE_RIGHT], 0.375F));
    mock.port_d.ready = false;
    STATUS(MOTOR_TM4C123_ERROR_IO, MotorTm4c123_Init(&motors[MOTOR_SIDE_LEFT], &cfg_left));
    STATUS(MOTOR_TM4C123_ERROR_BUSY, MotorTm4c123_Init(&rival, &cfg_left));
    STATUS(MOTOR_TM4C123_ERROR_FAULTED, MotorTm4c123_SetEffort(&motors[MOTOR_SIDE_LEFT], 0.5F));
    CheckCommand(MOTOR_SIDE_RIGHT, 25000U, 0.375F);
    mock.port_d.ready = true;
    STATUS(M_OK, MotorTm4c123_Deinit(&motors[MOTOR_SIDE_LEFT]));
    InitMotor(MOTOR_SIDE_LEFT);
    STATUS(M_OK, MotorTm4c123_SetEffort(&motors[MOTOR_SIDE_LEFT], 0.5F));
    mock.port_d.ready = false;
    STATUS(MOTOR_TM4C123_ERROR_IO, MotorTm4c123_SetEffort(&motors[MOTOR_SIDE_LEFT], 0.75F));
    TEST_ASSERT_EQUAL_HEX32(0U, REG(PWM_O_ENABLE) & Gate(MOTOR_SIDE_LEFT));
    STATUS(MOTOR_TM4C123_ERROR_FAULTED, MotorTm4c123_Stop(&motors[MOTOR_SIDE_LEFT]));
    CheckCommand(MOTOR_SIDE_RIGHT, 25000U, 0.375F);
    STATUS(MOTOR_TM4C123_ERROR_IO, MotorTm4c123_Deinit(&motors[MOTOR_SIDE_LEFT]));
    mock.port_d.ready = true;
    STATUS(M_OK, MotorTm4c123_Deinit(&motors[MOTOR_SIDE_LEFT]));
    InitMotor(MOTOR_SIDE_LEFT);
    CheckCommand(MOTOR_SIDE_LEFT, 25000U, 0.0F);
}

/* CT-MOTOR-007: observe actual PWM gate, width and GPIO event order. */
static void CheckDirectionWritesInactive(MotorSide side) {
    for (size_t i = 0U; i < mock.count; ++i) {
        if (mock.log[i].event == MOCK_GPIO_WRITE && mock.log[i].base == Base(side)) {
            TEST_ASSERT_EQUAL_HEX32(0U, mock.log[i].gates & Gate(side));
        }
    }
}

static void TestOrdering(void) {
    InitRoot(25000U);
    for (MotorSide side = MOTOR_SIDE_RIGHT; side < MOTOR_SIDE_COUNT; ++side) {
        mock.count = 0U;
        InitMotor(side);
        CheckDirectionWritesInactive(side);
        for (unsigned int sign = 0U; sign < 2U; ++sign) {
            mock.count = 0U;
            const float effort = sign == 0U ? 0.5F : -0.5F;
            STATUS(M_OK, MotorTm4c123_SetEffort(&motors[side], effort));
            CheckDirectionWritesInactive(side);
            size_t direction = mock.count;
            size_t width = mock.count;
            size_t enable = mock.count;
            for (size_t i = 0U; i < mock.count; ++i) {
                if (mock.log[i].event == MOCK_GPIO_WRITE && mock.log[i].base == Base(side)) {
                    direction = i;
                } else if (mock.log[i].event == MOCK_WIDTH) {
                    width = i;
                } else if (mock.log[i].event == MOCK_GATE &&
                           mock.log[i].arg == Gate(side) && mock.log[i].value == 1U) {
                    enable = i;
                }
            }
            TEST_ASSERT_TRUE(direction < width && width < enable && enable < mock.count);
            TEST_ASSERT_EQUAL_HEX32(Normal(side), side == MOTOR_SIDE_LEFT ?
                                   mock.log[enable].actions_a : mock.log[enable].actions_b);
            mock.count = 0U;
            STATUS(M_OK, MotorTm4c123_SetEffort(&motors[side], effort / 2.0F));
            TEST_ASSERT_EQUAL_UINT64(0U, CountEvent(MOCK_GPIO_WRITE));
            mock.count = 0U;
            STATUS(M_OK, MotorTm4c123_Stop(&motors[side]));
            CheckDirectionWritesInactive(side);
            TEST_ASSERT_EQUAL_INT(MOCK_GATE, mock.log[0].event);
            TEST_ASSERT_EQUAL_UINT32(0U, mock.log[0].value);
        }
        mock.count = 0U;
        STATUS(M_OK, MotorTm4c123_Deinit(&motors[side]));
        CheckDirectionWritesInactive(side);
        AssertNoRootMutation();
    }
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(TestSharedRootAndConflicts);
    RUN_TEST(TestQuantization);
    RUN_TEST(TestIndependentLifecycle);
    RUN_TEST(TestReachableFailures);
    RUN_TEST(TestOrdering);
    return UNITY_END();
}
