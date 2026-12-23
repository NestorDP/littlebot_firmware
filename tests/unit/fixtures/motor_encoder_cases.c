#include "motor_encoder_cases.h"
#include "littlebot_hal/hardware_driver/motor_tm4c123_adapter.h"
#include "mock_tivaware.h"
#include "mock_hwreg.h"
#include "unity.h"
#include "driverlib/gpio.h"
#include "driverlib/qei.h"
#include "driverlib/pwm.h"
#include "inc/hw_memmap.h"
#include "inc/hw_pwm.h"

#define EXPECT(expected, operation) TEST_ASSERT_EQUAL_INT((expected), (operation))
#define M_OK MOTOR_TM4C123_OK
#define D_OK MOTOR_DRIVER_OK
#define E_OK ENCODER_TM4C123_OK
#define DT UINT64_C(100000)

static MotorSide c_side, q_side;
static PwmTm4c123 pwm;
static EncoderTm4c123 enc[MOTOR_SIDE_COUNT];
static MotorTm4c123 motors[MOTOR_SIDE_COUNT];
static MotorDriver views[MOTOR_SIDE_COUNT];

static EncoderSide EncSide(MotorSide side) {
    return side == MOTOR_SIDE_RIGHT ? ENCODER_SIDE_RIGHT : ENCODER_SIDE_LEFT;
}
static uint32_t Base(MotorSide side) {
    return side == MOTOR_SIDE_RIGHT ? QEI1_BASE : QEI0_BASE;
}
static uint32_t Gate(MotorSide side) {
    return side == MOTOR_SIDE_RIGHT ? PWM_OUT_3_BIT : PWM_OUT_2_BIT;
}
static EncoderTm4c123Config EncConfig(MotorSide side) {
    const bool clock = side == c_side;
    const EncoderTm4c123Config cfg = {
        .side=EncSide(side), .mode=clock ? ENCODER_MODE_CLOCK_DIRECTION : ENCODER_MODE_QUADRATURE,
        .counts_per_wheel_rev=40U, .min_sample_interval_us=1000U,
        .max_sample_interval_us=(uint32_t)DT, .max_count_rate_hz=50U,
        .forward_level_high=clock,.initial_hint=clock ? ENCODER_HINT_FORWARD : ENCODER_HINT_NONE
    };
    return cfg;
}
static MotorTm4c123Config MotorConfig(MotorSide side) {
    return (MotorTm4c123Config){.pwm=&pwm,.side=side,.encoder=&enc[side]};
}
static void InitEncoder(MotorSide side) {
    const EncoderTm4c123Config cfg=EncConfig(side);
    EXPECT(E_OK,EncoderTm4c123_Init(&enc[side],&cfg));
}
static void InitMotor(MotorSide side) {
    const MotorTm4c123Config cfg=MotorConfig(side);
    EXPECT(M_OK,MotorTm4c123_Init(&motors[side],&cfg));
    EXPECT(D_OK,MotorTm4c123_BindDriver(&motors[side],&views[side]));
}
static void InitPwm(void) {
    const PwmTm4c123Config cfg={.period_ticks=25000U};
    EXPECT(PWM_TM4C123_OK,PwmTm4c123_Init(&pwm,&cfg));
}
static void InitAll(void) {
    InitPwm();
    InitEncoder(c_side); InitEncoder(q_side);
    InitMotor(c_side); InitMotor(q_side);
}
static void SamplePair(MotorSide side, uint64_t origin) {
    MotorDriverSample sample={.position_counts=123};
    EXPECT(MOTOR_DRIVER_ERROR_NOT_READY,MotorDriver_Sample(&views[side],origin,&sample));
    TEST_ASSERT_EQUAL_INT64(123,sample.position_counts);
    MockQei_Advance(Base(side),5);
    EXPECT(D_OK,MotorDriver_Sample(&views[side],origin+DT,&sample));
    TEST_ASSERT_EQUAL_INT64(5,sample.position_counts);
    TEST_ASSERT_EQUAL_INT32(5,sample.delta_counts);
    TEST_ASSERT_EQUAL_UINT64(origin+DT,sample.timestamp_us);
    TEST_ASSERT_EQUAL_UINT32((uint32_t)DT,sample.elapsed_us);
    TEST_ASSERT_FLOAT_WITHIN(0.000002F,0.785398F,sample.position_rad);
    TEST_ASSERT_FLOAT_WITHIN(0.00002F,7.853982F,sample.velocity_rad_s);
    EXPECT(side==c_side ? MOTOR_DRIVER_DIRECTION_INFERRED : MOTOR_DRIVER_DIRECTION_MEASURED,
           sample.direction_source);
}
void setUp(void) {
    MockTivaware_Reset();
    pwm=(PwmTm4c123){0};
    for (unsigned i=0U;i<(unsigned)MOTOR_SIDE_COUNT;++i) {
        enc[i]=(EncoderTm4c123){0}; motors[i]=(MotorTm4c123){0}; views[i]=(MotorDriver){0};
    }
}
void tearDown(void) {
    mock.count=0U;
    mock.port_c.ready=mock.port_d.ready=mock.port_e.ready=mock.port_f.ready=true;
    mock.qei0.ready=mock.qei1.ready=true;
    mock.qei0.reset_stuck=mock.qei1.reset_stuck=false;
    for (unsigned i=0U;i<(unsigned)MOTOR_SIDE_COUNT;++i) {
        MotorDriverStatus d=MotorDriver_Unbind(&views[i]);
        TEST_ASSERT_TRUE(d==D_OK || d==MOTOR_DRIVER_ERROR_NOT_INITIALIZED);
        MotorTm4c123Status m=MotorTm4c123_Deinit(&motors[i]);
        TEST_ASSERT_TRUE(m==M_OK || m==MOTOR_TM4C123_ERROR_NOT_INITIALIZED);
        EncoderTm4c123Status e=EncoderTm4c123_Deinit(&enc[i]);
        TEST_ASSERT_TRUE(e==E_OK || e==ENCODER_TM4C123_ERROR_NOT_INITIALIZED);
    }
    if (pwm.initialized) { EXPECT(PWM_TM4C123_OK,PwmTm4c123_Deinit(&pwm)); }
}

static void TestDependencyValidationBeforeReservation(void) {
    InitPwm();
    MotorTm4c123Config cfg=MotorConfig(c_side);
    size_t before=mock.count;
    EXPECT(MOTOR_TM4C123_ERROR_ENCODER,MotorTm4c123_Init(&motors[c_side],&cfg));
    TEST_ASSERT_EQUAL_UINT64(before,mock.count);
    cfg.encoder=NULL;
    EXPECT(MOTOR_TM4C123_ERROR_INVALID_ARGUMENT,MotorTm4c123_Init(&motors[c_side],&cfg));
    InitEncoder(q_side);
    cfg.encoder=&enc[q_side]; before=mock.count;
    EXPECT(MOTOR_TM4C123_ERROR_INVALID_ARGUMENT,MotorTm4c123_Init(&motors[c_side],&cfg));
    TEST_ASSERT_EQUAL_UINT64(before,mock.count);
    InitEncoder(c_side); InitMotor(c_side);
    EXPECT(D_OK,MotorDriver_Unbind(&views[c_side]));
    EXPECT(M_OK,MotorTm4c123_Deinit(&motors[c_side]));
    const size_t count=mock.count;
    EncoderTm4c123Info info;
    EXPECT(E_OK,EncoderTm4c123_GetInfo(&enc[c_side],&info));
    EXPECT(EncSide(c_side),info.side);
    TEST_ASSERT_EQUAL_UINT64(count,mock.count);
}

static void TestFeedbackGateAndIndependentAxes(void) {
    InitAll();
    EXPECT(MOTOR_DRIVER_ERROR_NOT_READY,MotorDriver_SetEffort(&views[c_side],0.5F));
    EXPECT(MOTOR_DRIVER_ERROR_NOT_READY,MotorDriver_SetEffort(&views[q_side],-0.5F));
    TEST_ASSERT_BITS_LOW(Gate(c_side)|Gate(q_side),MockHwreg_Read(PWM0_BASE+PWM_O_ENABLE));
    SamplePair(c_side,0U); SamplePair(q_side,1000U);
    EXPECT(D_OK,MotorDriver_SetEffort(&views[c_side],0.5F));
    EXPECT(D_OK,MotorDriver_SetEffort(&views[q_side],-0.25F));
    TEST_ASSERT_BITS_HIGH(Gate(c_side)|Gate(q_side),MockHwreg_Read(PWM0_BASE+PWM_O_ENABLE));
    float effort;
    EXPECT(D_OK,MotorDriver_GetEffort(&views[q_side],&effort));
    TEST_ASSERT_FLOAT_WITHIN(0.00001F,-0.25F,effort);
    EXPECT(D_OK,MotorDriver_Stop(&views[c_side]));
    TEST_ASSERT_BITS_LOW(Gate(c_side),MockHwreg_Read(PWM0_BASE+PWM_O_ENABLE));
    TEST_ASSERT_BITS_HIGH(Gate(q_side),MockHwreg_Read(PWM0_BASE+PWM_O_ENABLE));
    MockQei_Advance(Base(c_side),2);
    MotorDriverSample sample;
    EXPECT(D_OK,MotorDriver_Sample(&views[c_side],2U*DT,&sample));
    TEST_ASSERT_EQUAL_INT64(7,sample.position_counts);
    EncoderTm4c123Info info;
    EXPECT(E_OK,EncoderTm4c123_GetInfo(&enc[c_side],&info));
    EXPECT(ENCODER_HINT_FORWARD,info.hint);
}

static void TestExplicitHintChangeAndReauthorization(void) {
    InitAll(); SamplePair(c_side,0U); SamplePair(q_side,0U);
    EXPECT(MOTOR_DRIVER_ERROR_UNSUPPORTED,
           MotorDriver_SetDirectionHint(&views[q_side],MOTOR_DRIVER_HINT_REVERSE));
    EXPECT(MOTOR_DRIVER_ERROR_DIRECTION_HINT_REQUIRED,
           MotorDriver_SetEffort(&views[c_side],-0.3F));
    EXPECT(D_OK,MotorDriver_SetEffort(&views[c_side],0.3F));
    EXPECT(MOTOR_DRIVER_ERROR_REVERSAL_REQUIRED,
           MotorDriver_SetDirectionHint(&views[c_side],MOTOR_DRIVER_HINT_REVERSE));
    EXPECT(D_OK,MotorDriver_Stop(&views[c_side]));
    /* Synthetic quiet inputs; a real root must establish this independently. */
    EXPECT(D_OK,MotorDriver_SetDirectionHint(&views[c_side],MOTOR_DRIVER_HINT_REVERSE));
    EXPECT(MOTOR_DRIVER_ERROR_NOT_READY,MotorDriver_SetEffort(&views[c_side],-0.3F));
    MotorDriverSample sample={.position_counts=201};
    EXPECT(MOTOR_DRIVER_ERROR_NOT_READY,MotorDriver_Sample(&views[c_side],DT,&sample));
    TEST_ASSERT_EQUAL_INT64(201,sample.position_counts);
    EXPECT(D_OK,MotorDriver_Sample(&views[c_side],2U*DT,&sample));
    EXPECT(D_OK,MotorDriver_SetEffort(&views[c_side],-0.3F));
    EXPECT(MOTOR_DRIVER_ERROR_REVERSAL_REQUIRED,MotorDriver_SetEffort(&views[c_side],0.3F));
    EXPECT(D_OK,MotorDriver_SetDirectionHint(&views[c_side],MOTOR_DRIVER_HINT_REVERSE));
}

static void TestFeedbackLossQuiescesOnlyAffectedMotor(void) {
    InitAll(); SamplePair(c_side,0U); SamplePair(q_side,0U);
    EXPECT(D_OK,MotorDriver_SetEffort(&views[c_side],0.5F));
    EXPECT(D_OK,MotorDriver_SetEffort(&views[q_side],0.5F));
    MockTivaware_Qei(Base(q_side))->raw_flags=QEI_INTERROR;
    MotorDriverSample sample={.position_counts=123,.velocity_rad_s=91.0F};
    EXPECT(MOTOR_DRIVER_ERROR_DATA_LOSS,MotorDriver_Sample(&views[q_side],2U*DT,&sample));
    TEST_ASSERT_EQUAL_INT64(123,sample.position_counts);
    TEST_ASSERT_FLOAT_WITHIN(0.00001F,91.0F,sample.velocity_rad_s);
    TEST_ASSERT_BITS_LOW(Gate(q_side),MockHwreg_Read(PWM0_BASE+PWM_O_ENABLE));
    TEST_ASSERT_BITS_HIGH(Gate(c_side),MockHwreg_Read(PWM0_BASE+PWM_O_ENABLE));
    EXPECT(MOTOR_DRIVER_ERROR_FAULTED,MotorDriver_SetEffort(&views[q_side],0.5F));
    EXPECT(MOTOR_DRIVER_ERROR_FAULTED,MotorDriver_Stop(&views[q_side]));
    EXPECT(D_OK,MotorDriver_Unbind(&views[q_side]));
    EXPECT(M_OK,MotorTm4c123_Deinit(&motors[q_side]));
    EncoderTm4c123Info info;
    EXPECT(ENCODER_TM4C123_ERROR_FAULTED,EncoderTm4c123_GetInfo(&enc[q_side],&info));
    EXPECT(E_OK,EncoderTm4c123_Deinit(&enc[q_side]));
    InitEncoder(q_side); InitMotor(q_side);
    EXPECT(MOTOR_DRIVER_ERROR_NOT_READY,MotorDriver_SetEffort(&views[q_side],0.5F));
    SamplePair(q_side,3U*DT);
    EXPECT(D_OK,MotorDriver_SetEffort(&views[q_side],0.5F));
}
static void TestLostDependencyAndMetadata(void) {
    InitAll();
    EncoderTm4c123Info info={.side=ENCODER_SIDE_COUNT};
    EXPECT(ENCODER_TM4C123_ERROR_INVALID_ARGUMENT,EncoderTm4c123_GetInfo(NULL,&info));
    EXPECT(ENCODER_TM4C123_ERROR_INVALID_ARGUMENT,EncoderTm4c123_GetInfo(&enc[c_side],NULL));
    EXPECT(E_OK,EncoderTm4c123_GetInfo(&enc[c_side],&info));
    EXPECT(EncSide(c_side),info.side);
    SamplePair(c_side,0U); EXPECT(D_OK,MotorDriver_SetEffort(&views[c_side],0.3F));
    /* Deliberate negative test: root violates dependency lifetime. */
    EXPECT(E_OK,EncoderTm4c123_Deinit(&enc[c_side]));
    info.side=ENCODER_SIDE_COUNT;
    EXPECT(ENCODER_TM4C123_ERROR_NOT_INITIALIZED,EncoderTm4c123_GetInfo(&enc[c_side],&info));
    EXPECT(ENCODER_SIDE_COUNT,info.side);
    EXPECT(MOTOR_DRIVER_ERROR_FEEDBACK,MotorDriver_SetEffort(&views[c_side],0.4F));
    TEST_ASSERT_BITS_LOW(Gate(c_side),MockHwreg_Read(PWM0_BASE+PWM_O_ENABLE));
}
static void TestSampleIoFaultAndNoOutput(void) {
    InitAll(); SamplePair(c_side,0U);
    EXPECT(D_OK,MotorDriver_SetEffort(&views[c_side],0.3F));
    MockTivaware_Qei(Base(c_side))->ready=false;
    MotorDriverSample sample={.position_counts=999};
    EXPECT(MOTOR_DRIVER_ERROR_FEEDBACK,MotorDriver_Sample(&views[c_side],2U*DT,&sample));
    TEST_ASSERT_EQUAL_INT64(999,sample.position_counts);
    TEST_ASSERT_BITS_LOW(Gate(c_side),MockHwreg_Read(PWM0_BASE+PWM_O_ENABLE));
    EXPECT(MOTOR_DRIVER_ERROR_FAULTED,MotorDriver_Sample(&views[c_side],3U*DT,&sample));
}
static void TestHintIoFault(void) {
    InitAll(); SamplePair(c_side,0U);
    MockTivaware_Qei(Base(c_side))->ready=false;
    EXPECT(MOTOR_DRIVER_ERROR_FEEDBACK,
           MotorDriver_SetDirectionHint(&views[c_side],MOTOR_DRIVER_HINT_REVERSE));
    EXPECT(MOTOR_DRIVER_ERROR_FAULTED,MotorDriver_SetEffort(&views[c_side],0.3F));
}
static void TestBorrowedLifecycleAndPartialMotorFailure(void) {
    InitPwm(); InitEncoder(c_side);
    const MotorTm4c123Config cfg=MotorConfig(c_side);
    MockGpioPort *port=c_side==MOTOR_SIDE_RIGHT ? &mock.port_e : &mock.port_d;
    port->ready=false;
    EXPECT(MOTOR_TM4C123_ERROR_IO,MotorTm4c123_Init(&motors[c_side],&cfg));
    EXPECT(MOTOR_DRIVER_ERROR_FAULTED,MotorTm4c123_BindDriver(&motors[c_side],&views[c_side]));
    port->ready=true;
    EXPECT(M_OK,MotorTm4c123_Deinit(&motors[c_side]));
    EncoderTm4c123Info info;
    EXPECT(E_OK,EncoderTm4c123_GetInfo(&enc[c_side],&info));
    TEST_ASSERT_EQUAL_UINT32(1U,MockTivaware_Qei(Base(c_side))->resets);
    InitMotor(c_side); SamplePair(c_side,0U);
    EXPECT(D_OK,MotorDriver_Unbind(&views[c_side]));
    EXPECT(M_OK,MotorTm4c123_Deinit(&motors[c_side]));
    EXPECT(E_OK,EncoderTm4c123_GetInfo(&enc[c_side],&info));
    TEST_ASSERT_EQUAL_UINT32(1U,MockTivaware_Qei(Base(c_side))->resets);
    TEST_ASSERT_TRUE(pwm.initialized);
}
static void TestApiValidationAndGpioFault(void) {
    EncoderTm4c123Sample raw_sample;
    EXPECT(MOTOR_TM4C123_ERROR_INVALID_ARGUMENT, MotorTm4c123_Sample(NULL, 0U, &raw_sample));
    EXPECT(MOTOR_TM4C123_ERROR_INVALID_ARGUMENT, MotorTm4c123_Sample(&motors[c_side], 0U, NULL));
    EXPECT(MOTOR_TM4C123_ERROR_NOT_INITIALIZED,
           MotorTm4c123_Sample(&motors[c_side], 0U, &raw_sample));
    EXPECT(MOTOR_TM4C123_ERROR_INVALID_ARGUMENT,
           MotorTm4c123_SetDirectionHint(NULL, ENCODER_HINT_FORWARD));
    EXPECT(MOTOR_TM4C123_ERROR_INVALID_ARGUMENT,
           MotorTm4c123_SetDirectionHint(&motors[c_side], ENCODER_HINT_NONE));
    EXPECT(MOTOR_TM4C123_ERROR_NOT_INITIALIZED,
           MotorTm4c123_SetDirectionHint(&motors[c_side], ENCODER_HINT_FORWARD));
    EXPECT(MOTOR_DRIVER_ERROR_INVALID_ARGUMENT, MotorTm4c123_BindDriver(NULL, &views[c_side]));
    EXPECT(MOTOR_DRIVER_ERROR_INVALID_ARGUMENT, MotorTm4c123_BindDriver(&motors[c_side], NULL));
    EXPECT(MOTOR_DRIVER_ERROR_NOT_INITIALIZED,
           MotorTm4c123_BindDriver(&motors[c_side], &views[c_side]));
    InitAll();
    EXPECT(MOTOR_DRIVER_ERROR_ALREADY_INITIALIZED,
           MotorTm4c123_BindDriver(&motors[c_side], &views[c_side]));
    SamplePair(c_side, 0U);
    EXPECT(D_OK, MotorDriver_SetEffort(&views[c_side], 0.3F));
    MockGpioPort *port = c_side == MOTOR_SIDE_RIGHT ? &mock.port_e : &mock.port_d;
    port->ready = false;
    EXPECT(MOTOR_DRIVER_ERROR_IO, MotorDriver_SetEffort(&views[c_side], 0.5F));
    TEST_ASSERT_BITS_LOW(Gate(c_side), MockHwreg_Read(PWM0_BASE + PWM_O_ENABLE));
    EXPECT(MOTOR_DRIVER_ERROR_FAULTED,
           MotorDriver_SetDirectionHint(&views[c_side], MOTOR_DRIVER_HINT_FORWARD));
}

static void TestMetadataLossOnSampleAndHint(void) {
    InitAll();
    /* Deliberate lifecycle violation under hardware mocks only. */
    EXPECT(E_OK, EncoderTm4c123_Deinit(&enc[c_side]));
    EXPECT(E_OK, EncoderTm4c123_Deinit(&enc[q_side]));
    MotorDriverSample sample = {.position_counts = 123};
    EXPECT(MOTOR_DRIVER_ERROR_FEEDBACK, MotorDriver_Sample(&views[q_side], 0U, &sample));
    TEST_ASSERT_EQUAL_INT64(123, sample.position_counts);
    EXPECT(MOTOR_DRIVER_ERROR_FEEDBACK,
           MotorDriver_SetDirectionHint(&views[c_side], MOTOR_DRIVER_HINT_FORWARD));
    EXPECT(MOTOR_DRIVER_ERROR_FAULTED, MotorDriver_SetEffort(&views[q_side], 0.5F));
}
int MotorEncoderCases_Run(MotorSide clock_side) {
    c_side=clock_side;
    q_side=c_side==MOTOR_SIDE_RIGHT ? MOTOR_SIDE_LEFT : MOTOR_SIDE_RIGHT;
    UNITY_BEGIN();
    RUN_TEST(TestDependencyValidationBeforeReservation);
    RUN_TEST(TestFeedbackGateAndIndependentAxes);
    RUN_TEST(TestExplicitHintChangeAndReauthorization);
    RUN_TEST(TestFeedbackLossQuiescesOnlyAffectedMotor);
    RUN_TEST(TestLostDependencyAndMetadata);
    RUN_TEST(TestSampleIoFaultAndNoOutput);
    RUN_TEST(TestHintIoFault);
    RUN_TEST(TestBorrowedLifecycleAndPartialMotorFailure);
    RUN_TEST(TestApiValidationAndGpioFault);
    RUN_TEST(TestMetadataLossOnSampleAndHint);
    return UNITY_END();
}
