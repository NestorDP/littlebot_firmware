#include "encoder_tm4c123_cases.h"

#include <math.h>
#include "unity.h"
#include "mock_tivaware.h"
#include "mock_hwreg.h"
#include "driverlib/gpio.h"
#include "driverlib/qei.h"
#include "inc/hw_memmap.h"
#include "inc/hw_gpio.h"
#include "inc/hw_qei.h"

#define OK ENCODER_TM4C123_OK
#define INVALID ENCODER_TM4C123_ERROR_INVALID_ARGUMENT
#define UNOWNED ENCODER_TM4C123_ERROR_NOT_INITIALIZED
#define OWNED ENCODER_TM4C123_ERROR_ALREADY_INITIALIZED
#define BUSY ENCODER_TM4C123_ERROR_BUSY
#define IO ENCODER_TM4C123_ERROR_IO
#define EARLY ENCODER_TM4C123_ERROR_NOT_READY
#define LOSS ENCODER_TM4C123_ERROR_DATA_LOSS
#define UNSUPPORTED ENCODER_TM4C123_ERROR_UNSUPPORTED
#define FAULT ENCODER_TM4C123_ERROR_FAULTED
#define EXPECT(status,call) TEST_ASSERT_EQUAL_INT(status,(call))
#define PI 3.14159265358979323846
#define DT UINT32_C(100000)

static EncoderSide c_side;
static EncoderSide q_side;
static EncoderTm4c123 c, q, other;
static EncoderTm4c123Config cc, qc;
static EncoderTm4c123Sample sample;
static const EncoderTm4c123Sample sentinel = {
    .position_counts=123, .delta_counts=-33, .timestamp_us=987, .elapsed_us=99,
    .position_rad=1.25F,.velocity_rad_s=-1.25F,.direction_source=ENCODER_DIRECTION_MEASURED
};

static uint32_t Base(EncoderSide side) {
    return side == ENCODER_SIDE_RIGHT ? QEI1_BASE : QEI0_BASE;
}
static MockQei *Qei(EncoderSide side) { return MockTivaware_Qei(Base(side)); }
static MockGpioPort *Phase(EncoderSide side) {
    return side == ENCODER_SIDE_RIGHT ? &mock.port_c : &mock.port_d;
}
static MockGpioPort *Direction(void) {
    return c_side == ENCODER_SIDE_RIGHT ? &mock.port_f : &mock.port_c;
}
static uint32_t DirMask(void) {
    return c_side == ENCODER_SIDE_RIGHT ? GPIO_PIN_4 : GPIO_PIN_7;
}
static uint32_t DirBase(void) {
    return c_side == ENCODER_SIDE_RIGHT ? GPIO_PORTF_BASE : GPIO_PORTC_BASE;
}
static EncoderTm4c123Config Config(EncoderSide side, EncoderMode mode) {
    const EncoderTm4c123Config cfg = {.side=side,.mode=mode,.counts_per_wheel_rev=40U,
        .min_sample_interval_us=1000U,.max_sample_interval_us=DT,.max_count_rate_hz=50U,
        .forward_level_high=mode==ENCODER_MODE_CLOCK_DIRECTION,
        .initial_hint=mode==ENCODER_MODE_CLOCK_DIRECTION ? ENCODER_HINT_FORWARD:ENCODER_HINT_NONE};
    return cfg;
}
static void AssertUnchanged(void) {
    TEST_ASSERT_EQUAL_INT64(sentinel.position_counts,sample.position_counts);
    TEST_ASSERT_EQUAL_INT32(sentinel.delta_counts,sample.delta_counts);
    TEST_ASSERT_EQUAL_UINT64(sentinel.timestamp_us,sample.timestamp_us);
    TEST_ASSERT_EQUAL_UINT32(sentinel.elapsed_us,sample.elapsed_us);
    TEST_ASSERT_FLOAT_WITHIN(0.000001F,sentinel.position_rad,sample.position_rad);
    TEST_ASSERT_FLOAT_WITHIN(0.000001F,sentinel.velocity_rad_s,sample.velocity_rad_s);
    TEST_ASSERT_EQUAL_INT(sentinel.direction_source,sample.direction_source);
}
static void AssertClose(double expected, float actual) {
    TEST_ASSERT_TRUE(isfinite(actual));
    TEST_ASSERT_TRUE(fabs((double)actual-expected) <= fmax(1e-6,2e-6*fabs(expected)));
}
static void AssertSample(int64_t position, int32_t delta, uint64_t time, uint32_t elapsed,
                         uint32_t counts, EncoderDirectionSource source) {
    TEST_ASSERT_EQUAL_INT64(position,sample.position_counts);
    TEST_ASSERT_EQUAL_INT32(delta,sample.delta_counts);
    TEST_ASSERT_EQUAL_UINT64(time,sample.timestamp_us);
    TEST_ASSERT_EQUAL_UINT32(elapsed,sample.elapsed_us);
    TEST_ASSERT_EQUAL_INT(source,sample.direction_source);
    AssertClose(2.0*PI*(double)position/(double)counts,sample.position_rad);
    AssertClose(2.0*PI*(double)delta*1000000.0/((double)counts*(double)elapsed),sample.velocity_rad_s);
}
static size_t Find(MockEvent event, uint32_t base, size_t start) {
    for (size_t i=start;i<mock.count;++i) {
        if (mock.log[i].event==event && mock.log[i].base==base) { return i; }
    }
    TEST_FAIL_MESSAGE("Expected event missing");
    return mock.count;
}
static void Origin(EncoderTm4c123 *obj, EncoderSide side, uint32_t pos, uint64_t time) {
    Qei(side)->position=pos;
    sample=sentinel;
    EXPECT(EARLY,EncoderTm4c123_Sample(obj,time,&sample));
    AssertUnchanged();
}
static void InitBoth(void) {
    EXPECT(OK,EncoderTm4c123_Init(&c,&cc));
    EXPECT(OK,EncoderTm4c123_Init(&q,&qc));
}
void setUp(void) {
    MockTivaware_Reset();
    c=(EncoderTm4c123){0}; q=(EncoderTm4c123){0}; other=(EncoderTm4c123){0};
    cc=Config(c_side,ENCODER_MODE_CLOCK_DIRECTION);
    qc=Config(q_side,ENCODER_MODE_QUADRATURE);
    sample=sentinel;
}
void tearDown(void) {
    /* Restore injected readiness before controlled release; do not reset owners. */
    mock.qei0.ready=mock.qei1.ready=true;
    mock.qei0.ready_after=mock.qei1.ready_after=0U;
    mock.qei0.reset_stuck=mock.qei1.reset_stuck=false;
    mock.qei0.reset_not_ready=mock.qei1.reset_not_ready=false;
    mock.port_c.ready=mock.port_d.ready=mock.port_f.ready=true;
    mock.port_c.ready_after=mock.port_d.ready_after=mock.port_f.ready_after=0U;
    EncoderTm4c123Status rc=EncoderTm4c123_Deinit(&c);
    TEST_ASSERT_TRUE(rc==OK || rc==UNOWNED);
    rc=EncoderTm4c123_Deinit(&q); TEST_ASSERT_TRUE(rc==OK || rc==UNOWNED);
    rc=EncoderTm4c123_Deinit(&other); TEST_ASSERT_TRUE(rc==OK || rc==UNOWNED);
}

/* UT-ENCODER-001 */
static void TestInitMappingOrderAndCopiedConfig(void) {
    mock.port_c.value=GPIO_PIN_0;
    mock.port_f.value=GPIO_PIN_1;
    mock.port_d.output=GPIO_PIN_2;
    mock.port_c.output=GPIO_PIN_3;
    InitBoth();
    TEST_ASSERT_EQUAL_UINT32(UINT32_MAX,Qei(c_side)->max_position);
    TEST_ASSERT_EQUAL_UINT32(UINT32_MAX,Qei(q_side)->max_position);
    TEST_ASSERT_EQUAL_HEX32(QEI_CONFIG_CLOCK_DIR|QEI_CONFIG_CAPTURE_A,Qei(c_side)->config);
    TEST_ASSERT_EQUAL_HEX32(QEI_CONFIG_QUADRATURE|QEI_CONFIG_CAPTURE_A_B,Qei(q_side)->config);
    TEST_ASSERT_EQUAL_HEX32(GPIO_PIN_5|GPIO_PIN_6,mock.port_c.qei);
    TEST_ASSERT_EQUAL_HEX32(GPIO_PIN_6|GPIO_PIN_7,mock.port_d.qei);
    TEST_ASSERT_BITS_HIGH(DirMask(),Direction()->output);
    TEST_ASSERT_BITS_HIGH(DirMask(),Direction()->value);
    TEST_ASSERT_BITS_HIGH(GPIO_PIN_2,mock.port_d.output);
    TEST_ASSERT_BITS_HIGH(GPIO_PIN_3,mock.port_c.output);
    TEST_ASSERT_BITS_HIGH(GPIO_PIN_0,mock.port_c.value);
    TEST_ASSERT_BITS_HIGH(GPIO_PIN_1,mock.port_f.value);
    TEST_ASSERT_EQUAL_HEX32(0x7fU,MockHwreg_Read(GPIO_PORTD_BASE+GPIO_O_CR));
    TEST_ASSERT_EQUAL_HEX32(GPIO_LOCK_LOCKED,MockHwreg_Read(GPIO_PORTD_BASE+GPIO_O_LOCK));
    size_t first=Find(MOCK_GPIO_WRITE,DirBase(),0U);
    size_t output=Find(MOCK_GPIO_OUTPUT,DirBase(),first+1U);
    (void)Find(MOCK_GPIO_WRITE,DirBase(),output+1U);
    for (unsigned side=0U;side<2U;++side) {
        const uint32_t base=Base((EncoderSide)side);
        size_t reset=Find(MOCK_QEI_RESET,base,0U);
        size_t disable=Find(MOCK_QEI_INT_DISABLE,base,reset+1U);
        size_t configure=Find(MOCK_QEI_CONFIG,base,disable+1U);
        size_t pre=Find(MOCK_QEI_POSITION_SET,base,configure+1U);
        size_t enable=Find(MOCK_QEI_ENABLE,base,pre+1U);
        (void)Find(MOCK_QEI_POSITION_SET,base,enable+1U);
        TEST_ASSERT_BITS_HIGH(QEI_CTL_ENABLE,MockHwreg_Read(base+QEI_O_CTL));
        TEST_ASSERT_BITS_LOW(QEI_CTL_VELEN,MockHwreg_Read(base+QEI_O_CTL));
        TEST_ASSERT_EQUAL_UINT32(0U,Qei((EncoderSide)side)->int_mask);
    }
    cc.counts_per_wheel_rev=80U;
    Origin(&c,c_side,0U,0U);
    MockQei_Advance(Base(c_side),5);
    EXPECT(OK,EncoderTm4c123_Sample(&c,DT,&sample));
    AssertSample(5,5,DT,DT,40U,ENCODER_DIRECTION_INFERRED);
}

/* UT-ENCODER-002/003 */
static void TestInvalidAndUnsupported(void) {
    EXPECT(INVALID,EncoderTm4c123_Init(NULL,&cc));
    EXPECT(INVALID,EncoderTm4c123_Init(&c,NULL));
    EXPECT(INVALID,EncoderTm4c123_Sample(NULL,0U,&sample));
    EXPECT(INVALID,EncoderTm4c123_Sample(&c,0U,NULL));
    EXPECT(INVALID,EncoderTm4c123_Deinit(NULL));
    EXPECT(INVALID,EncoderTm4c123_SetDirectionHint(NULL,ENCODER_HINT_FORWARD));
    EXPECT(INVALID,EncoderTm4c123_SetDirectionHint(&c,ENCODER_HINT_NONE));
    EncoderTm4c123Config bad=cc;
    bad.side=(EncoderSide)99; EXPECT(INVALID,EncoderTm4c123_Init(&c,&bad));
    bad=cc; bad.mode=(EncoderMode)99; EXPECT(INVALID,EncoderTm4c123_Init(&c,&bad));
    bad=cc; bad.counts_per_wheel_rev=0U; EXPECT(INVALID,EncoderTm4c123_Init(&c,&bad));
    bad=cc; bad.min_sample_interval_us=0U; EXPECT(INVALID,EncoderTm4c123_Init(&c,&bad));
    bad=cc; bad.max_sample_interval_us=0U; EXPECT(INVALID,EncoderTm4c123_Init(&c,&bad));
    bad=cc; bad.min_sample_interval_us=DT+1U; EXPECT(INVALID,EncoderTm4c123_Init(&c,&bad));
    bad=cc; bad.max_count_rate_hz=0U; EXPECT(INVALID,EncoderTm4c123_Init(&c,&bad));
    bad=cc; bad.max_count_rate_hz=UINT32_C(2147483648); bad.max_sample_interval_us=1000000U;
    EXPECT(INVALID,EncoderTm4c123_Init(&c,&bad));
    bad=cc; bad.initial_hint=ENCODER_HINT_NONE; EXPECT(INVALID,EncoderTm4c123_Init(&c,&bad));
    bad=qc; bad.initial_hint=ENCODER_HINT_FORWARD; EXPECT(INVALID,EncoderTm4c123_Init(&q,&bad));
    bad=qc; bad.forward_level_high=true; EXPECT(INVALID,EncoderTm4c123_Init(&q,&bad));
    bad=Config(c_side,ENCODER_MODE_QUADRATURE); EXPECT(UNSUPPORTED,EncoderTm4c123_Init(&c,&bad));
    bad=Config(q_side,ENCODER_MODE_CLOCK_DIRECTION); EXPECT(UNSUPPORTED,EncoderTm4c123_Init(&q,&bad));
    EXPECT(UNOWNED,EncoderTm4c123_Sample(&c,0U,&sample)); AssertUnchanged();
    EXPECT(UNOWNED,EncoderTm4c123_Deinit(&c));
    EXPECT(UNOWNED,EncoderTm4c123_SetDirectionHint(&c,ENCODER_HINT_FORWARD));
    TEST_ASSERT_EQUAL_UINT32(0U,mock.count);
    TEST_ASSERT_EQUAL_UINT32(0U,mock.qei0.polls+mock.qei1.polls+mock.port_c.polls+
        mock.port_d.polls+mock.port_f.polls);
}
static void TestOwnershipPrecedenceAndReuse(void) {
    InitBoth();
    const size_t calls=mock.count;
    EXPECT(OWNED,EncoderTm4c123_Init(&c,&qc));
    EXPECT(BUSY,EncoderTm4c123_Init(&other,&cc));
    EncoderTm4c123Config bad=cc; bad.counts_per_wheel_rev=0U;
    EXPECT(INVALID,EncoderTm4c123_Init(&c,&bad));
    bad=Config(c_side,ENCODER_MODE_QUADRATURE);
    EXPECT(UNSUPPORTED,EncoderTm4c123_Init(&other,&bad));
    other=c; /* deliberate out-of-contract identity negative test */
    EXPECT(UNOWNED,EncoderTm4c123_Sample(&other,0U,&sample));
    EXPECT(UNOWNED,EncoderTm4c123_SetDirectionHint(&other,ENCODER_HINT_FORWARD));
    EXPECT(UNOWNED,EncoderTm4c123_Deinit(&other));
    TEST_ASSERT_EQUAL_UINT32(calls,mock.count);
    other=(EncoderTm4c123){0};
    EXPECT(OK,EncoderTm4c123_Deinit(&c));
    EXPECT(OK,EncoderTm4c123_Init(&other,&cc));
    EXPECT(UNOWNED,EncoderTm4c123_Deinit(&c));
}

/* UT-ENCODER-004 */
static void TestClockTimeoutsAndLastPoll(void) {
    Qei(c_side)->ready=false;
    EXPECT(IO,EncoderTm4c123_Init(&c,&cc));
    TEST_ASSERT_EQUAL_UINT32(100000U,Qei(c_side)->polls);
    TEST_ASSERT_EQUAL_UINT32(0U,Qei(c_side)->resets);
    EXPECT(FAULT,EncoderTm4c123_Init(&c,&cc));
    EXPECT(BUSY,EncoderTm4c123_Init(&other,&cc));
    EXPECT(FAULT,EncoderTm4c123_Sample(&c,0U,&sample)); AssertUnchanged();
    EXPECT(OK,EncoderTm4c123_Deinit(&c));
    Qei(c_side)->ready=true;
    Phase(c_side)->ready=false;
    EXPECT(IO,EncoderTm4c123_Init(&c,&cc));
    TEST_ASSERT_EQUAL_UINT32(100000U,Phase(c_side)->polls);
    TEST_ASSERT_EQUAL_UINT32(0U,Qei(c_side)->resets);
    EXPECT(OK,EncoderTm4c123_Deinit(&c));
    Phase(c_side)->ready=true;
    Direction()->ready=false;
    EXPECT(IO,EncoderTm4c123_Init(&c,&cc));
    TEST_ASSERT_EQUAL_UINT32(100000U,Direction()->polls);
    TEST_ASSERT_EQUAL_UINT32(0U,Qei(c_side)->resets);
    EXPECT(OK,EncoderTm4c123_Deinit(&c));
    Direction()->ready=true;
    Qei(c_side)->polls=0U; Qei(c_side)->ready_after=99999U;
    EXPECT(OK,EncoderTm4c123_Init(&c,&cc));
    /* 100000 initial polls and one after reset. */
    TEST_ASSERT_EQUAL_UINT32(100001U,Qei(c_side)->polls);
}
static void TestInitResetAndEnableFailure(void) {
    Qei(q_side)->reset_not_ready=true;
    EXPECT(IO,EncoderTm4c123_Init(&q,&qc));
    TEST_ASSERT_EQUAL_UINT32(100001U,Qei(q_side)->polls);
    EXPECT(IO,EncoderTm4c123_Deinit(&q));
    Qei(q_side)->ready=true; Qei(q_side)->reset_not_ready=false;
    EXPECT(OK,EncoderTm4c123_Deinit(&q));
    Qei(q_side)->enable_stuck=true;
    EXPECT(IO,EncoderTm4c123_Init(&q,&qc));
    TEST_ASSERT_BITS_HIGH(q_side==ENCODER_SIDE_RIGHT ? GPIO_PIN_5:GPIO_PIN_6,Phase(q_side)->qei);
    EXPECT(OK,EncoderTm4c123_Deinit(&q));
    TEST_ASSERT_EQUAL_UINT32(0U,Phase(q_side)->qei);
    Qei(q_side)->enable_stuck=false;
    MockHwreg_Write(Base(q_side)+QEI_O_CTL,QEI_CTL_ENABLE);
    Qei(q_side)->reset_stuck=true;
    EXPECT(IO,EncoderTm4c123_Init(&q,&qc));
    Qei(q_side)->reset_stuck=false;
    EXPECT(OK,EncoderTm4c123_Deinit(&q));
}

/* UT-ENCODER-005 through 008 */
static void TestOriginEarlyAndExactMinimum(void) {
    EXPECT(OK,EncoderTm4c123_Init(&q,&qc));
    const uint64_t t=UINT64_C(4294967296);
    Origin(&q,q_side,800U,t);
    const size_t before=mock.count;
    MockQei_Advance(Base(q_side),1);
    EXPECT(EARLY,EncoderTm4c123_Sample(&q,t,&sample)); AssertUnchanged();
    EXPECT(EARLY,EncoderTm4c123_Sample(&q,t+999U,&sample)); AssertUnchanged();
    TEST_ASSERT_EQUAL_UINT32(before,mock.count);
    TEST_ASSERT_EQUAL_UINT32(1U,Qei(q_side)->reads);
    EXPECT(OK,EncoderTm4c123_Sample(&q,t+1000U,&sample));
    AssertSample(1,1,t+1000U,1000U,40U,ENCODER_DIRECTION_MEASURED);
}
static void TestSignedWrapZeroAndInverted(void) {
    qc.invert_count=true;
    InitBoth();
    Origin(&c,c_side,UINT32_MAX-2U,0U);
    Origin(&q,q_side,2U,0U);
    MockQei_Advance(Base(c_side),5); MockQei_Advance(Base(q_side),-5);
    EXPECT(OK,EncoderTm4c123_Sample(&c,DT,&sample));
    AssertSample(5,5,DT,DT,40U,ENCODER_DIRECTION_INFERRED);
    EXPECT(OK,EncoderTm4c123_Sample(&q,DT,&sample));
    AssertSample(5,5,DT,DT,40U,ENCODER_DIRECTION_MEASURED);
    MockQei_Advance(Base(c_side),-5); MockQei_Advance(Base(q_side),5);
    EXPECT(OK,EncoderTm4c123_Sample(&c,2U*DT,&sample));
    AssertSample(0,-5,2U*DT,DT,40U,ENCODER_DIRECTION_INFERRED);
    EXPECT(OK,EncoderTm4c123_Sample(&q,2U*DT,&sample));
    AssertSample(0,-5,2U*DT,DT,40U,ENCODER_DIRECTION_MEASURED);
    EXPECT(OK,EncoderTm4c123_Sample(&c,3U*DT,&sample));
    AssertSample(0,0,3U*DT,DT,40U,ENCODER_DIRECTION_INFERRED);
}
static void TestOneCountWrapAndHalfRange(void) {
    EXPECT(OK,EncoderTm4c123_Init(&c,&cc));
    Origin(&c,c_side,UINT32_MAX,0U);
    MockQei_Advance(Base(c_side),1);
    EXPECT(OK,EncoderTm4c123_Sample(&c,DT,&sample)); TEST_ASSERT_EQUAL_INT32(1,sample.delta_counts);
    MockQei_Advance(Base(c_side),-1);
    EXPECT(OK,EncoderTm4c123_Sample(&c,2U*DT,&sample)); TEST_ASSERT_EQUAL_INT32(-1,sample.delta_counts);
    Qei(c_side)->position+=UINT32_C(2147483648);
    sample=sentinel;
    EXPECT(LOSS,EncoderTm4c123_Sample(&c,3U*DT,&sample)); AssertUnchanged();
    EXPECT(FAULT,EncoderTm4c123_Sample(&c,4U*DT,&sample)); AssertUnchanged();
}
static void TestTimeLossAndNewOrigin(void) {
    EXPECT(OK,EncoderTm4c123_Init(&q,&qc));
    Origin(&q,q_side,3U,1000U);
    EXPECT(LOSS,EncoderTm4c123_Sample(&q,999U,&sample)); AssertUnchanged();
    EXPECT(OK,EncoderTm4c123_Deinit(&q));
    EXPECT(OK,EncoderTm4c123_Init(&q,&qc));
    Origin(&q,q_side,8U,1000U);
    EXPECT(LOSS,EncoderTm4c123_Sample(&q,1000U+DT+1U,&sample)); AssertUnchanged();
    EXPECT(FAULT,EncoderTm4c123_Init(&q,&qc));
    EXPECT(OK,EncoderTm4c123_Deinit(&q));
    EXPECT(OK,EncoderTm4c123_Init(&q,&qc));
    Origin(&q,q_side,100U,0U);
    EXPECT(OK,EncoderTm4c123_Sample(&q,DT,&sample)); TEST_ASSERT_EQUAL_INT64(0,sample.position_counts);
}

/* UT-ENCODER-009/010 */
static void TestRateCeilAndExcessBothSigns(void) {
    for (int32_t sign=-1; sign<=1; sign+=2) {
        EXPECT(OK,EncoderTm4c123_Init(&c,&cc));
        Origin(&c,c_side,50U,0U);
        MockQei_Advance(Base(c_side),sign);
        EXPECT(OK,EncoderTm4c123_Sample(&c,1000U,&sample)); /* ceil(0.05) = 1 */
        TEST_ASSERT_EQUAL_INT32(sign,sample.delta_counts);
        MockQei_Advance(Base(c_side),sign*5);
        EXPECT(OK,EncoderTm4c123_Sample(&c,101000U,&sample)); /* exact 5 */
        MockQei_Advance(Base(c_side),sign*6);
        sample=sentinel;
        EXPECT(LOSS,EncoderTm4c123_Sample(&c,201000U,&sample)); AssertUnchanged();
        EXPECT(OK,EncoderTm4c123_Deinit(&c));
    }
}
static void TestMaximumUnambiguousConfig(void) {
    qc.max_sample_interval_us=1000000U;
    qc.max_count_rate_hz=UINT32_C(2147483647);
    EXPECT(OK,EncoderTm4c123_Init(&q,&qc));
    Origin(&q,q_side,0U,0U);
    MockQei_Advance(Base(q_side),INT32_MAX);
    EXPECT(OK,EncoderTm4c123_Sample(&q,1000000U,&sample));
    AssertSample(INT32_MAX,INT32_MAX,1000000U,1000000U,40U,ENCODER_DIRECTION_MEASURED);
    MockQei_Advance(Base(q_side),-INT32_MAX);
    EXPECT(OK,EncoderTm4c123_Sample(&q,2000000U,&sample));
    AssertSample(0,-INT32_MAX,2000000U,1000000U,40U,ENCODER_DIRECTION_MEASURED);
}
static void TestAccumulatorLimitsWhiteBox(void) {
    /* Private state seeding solely for infeasible-to-reach host boundaries. */
    EXPECT(OK,EncoderTm4c123_Init(&c,&cc));
    Origin(&c,c_side,0U,0U);
    c.accumulated_counts=INT64_MAX-1;
    MockQei_Advance(Base(c_side),1);
    EXPECT(OK,EncoderTm4c123_Sample(&c,DT,&sample));
    AssertSample(INT64_MAX,1,DT,DT,40U,ENCODER_DIRECTION_INFERRED);
    MockQei_Advance(Base(c_side),1); sample=sentinel;
    EXPECT(LOSS,EncoderTm4c123_Sample(&c,2U*DT,&sample)); AssertUnchanged();
    EXPECT(OK,EncoderTm4c123_Deinit(&c));
    EXPECT(OK,EncoderTm4c123_Init(&c,&cc)); Origin(&c,c_side,0U,0U);
    c.accumulated_counts=INT64_MIN+1;
    MockQei_Advance(Base(c_side),-1);
    EXPECT(OK,EncoderTm4c123_Sample(&c,DT,&sample));
    AssertSample(INT64_MIN,-1,DT,DT,40U,ENCODER_DIRECTION_INFERRED);
    MockQei_Advance(Base(c_side),-1); sample=sentinel;
    EXPECT(LOSS,EncoderTm4c123_Sample(&c,2U*DT,&sample)); AssertUnchanged();
}
static void TestScalingAcrossCalibrationValues(void) {
    const uint32_t counts[]={1U,40U,80U,UINT32_MAX};
    for (size_t i=0U;i<sizeof(counts)/sizeof(counts[0]);++i) {
        qc.counts_per_wheel_rev=counts[i];
        EXPECT(OK,EncoderTm4c123_Init(&q,&qc)); Origin(&q,q_side,0U,0U);
        MockQei_Advance(Base(q_side),-3);
        EXPECT(OK,EncoderTm4c123_Sample(&q,60000U,&sample));
        AssertSample(-3,-3,60000U,60000U,counts[i],ENCODER_DIRECTION_MEASURED);
        EXPECT(OK,EncoderTm4c123_Deinit(&q));
    }
}

/* UT-ENCODER-011 */
static void TestHintPolarityIdempotenceAndMode(void) {
    cc.forward_level_high=false; cc.initial_hint=ENCODER_HINT_REVERSE;
    InitBoth();
    TEST_ASSERT_BITS_HIGH(DirMask(),Direction()->value);
    Origin(&c,c_side,0U,0U);
    size_t before=mock.count;
    EXPECT(OK,EncoderTm4c123_SetDirectionHint(&c,ENCODER_HINT_REVERSE));
    EXPECT(UNSUPPORTED,EncoderTm4c123_SetDirectionHint(&q,ENCODER_HINT_FORWARD));
    TEST_ASSERT_EQUAL_UINT32(before,mock.count);
    EXPECT(OK,EncoderTm4c123_SetDirectionHint(&c,ENCODER_HINT_FORWARD));
    TEST_ASSERT_BITS_LOW(DirMask(),Direction()->value);
    TEST_ASSERT_EQUAL_UINT32(before+1U,mock.count);
    TEST_ASSERT_EQUAL_HEX32(DirBase(),mock.log[before].base);
    TEST_ASSERT_EQUAL_HEX32(DirMask(),mock.log[before].arg);
    MockQei_Advance(Base(c_side),1);
    EXPECT(OK,EncoderTm4c123_Sample(&c,DT,&sample));
    AssertSample(1,1,DT,DT,40U,ENCODER_DIRECTION_INFERRED);
    Direction()->ready=false;
    EXPECT(IO,EncoderTm4c123_SetDirectionHint(&c,ENCODER_HINT_REVERSE));
    EXPECT(FAULT,EncoderTm4c123_SetDirectionHint(&c,ENCODER_HINT_FORWARD));
}
static void TestHintWithUnexpectedDisabledQei(void) {
    EXPECT(OK,EncoderTm4c123_Init(&c,&cc));
    MockHwreg_Write(Base(c_side)+QEI_O_CTL,0U);
    const size_t before=mock.count;
    EXPECT(IO,EncoderTm4c123_SetDirectionHint(&c,ENCODER_HINT_REVERSE));
    TEST_ASSERT_EQUAL_UINT32(before,mock.count);
}
static void TestForwardHighHint(void) {
    EXPECT(OK,EncoderTm4c123_Init(&c,&cc));
    EXPECT(OK,EncoderTm4c123_SetDirectionHint(&c,ENCODER_HINT_REVERSE));
    TEST_ASSERT_BITS_LOW(DirMask(),Direction()->value);
    EXPECT(OK,EncoderTm4c123_SetDirectionHint(&c,ENCODER_HINT_FORWARD));
    TEST_ASSERT_BITS_HIGH(DirMask(),Direction()->value);
}

/* UT-ENCODER-012 */
static void TestRawErrorsBeforeAndAfterRead(void) {
    EXPECT(OK,EncoderTm4c123_Init(&q,&qc));
    Qei(q_side)->raw_flags=QEI_INTERROR;
    EXPECT(LOSS,EncoderTm4c123_Sample(&q,0U,&sample)); AssertUnchanged();
    TEST_ASSERT_EQUAL_UINT32(0U,Qei(q_side)->reads);
    EXPECT(BUSY,EncoderTm4c123_Init(&other,&qc));
    EXPECT(OK,EncoderTm4c123_Deinit(&q));
    EXPECT(OK,EncoderTm4c123_Init(&q,&qc)); Origin(&q,q_side,0U,0U);
    Qei(q_side)->flags_after_read=QEI_INTERROR;
    EXPECT(LOSS,EncoderTm4c123_Sample(&q,DT,&sample)); AssertUnchanged();
    EXPECT(FAULT,EncoderTm4c123_Sample(&q,2U*DT,&sample));
}
static void TestRuntimeReadinessAndEnableLoss(void) {
    EXPECT(OK,EncoderTm4c123_Init(&c,&cc));
    Qei(c_side)->ready=false;
    EXPECT(IO,EncoderTm4c123_Sample(&c,0U,&sample)); AssertUnchanged();
    TEST_ASSERT_EQUAL_UINT32(0U,Qei(c_side)->reads);
    Qei(c_side)->ready=true;
    EXPECT(OK,EncoderTm4c123_Deinit(&c));
    EXPECT(OK,EncoderTm4c123_Init(&q,&qc)); Origin(&q,q_side,0U,0U);
    Phase(q_side)->ready=false;
    EXPECT(IO,EncoderTm4c123_Sample(&q,DT,&sample)); AssertUnchanged();
    TEST_ASSERT_EQUAL_UINT32(1U,Qei(q_side)->reads);
    Phase(q_side)->ready=true;
    EXPECT(OK,EncoderTm4c123_Deinit(&q));
    EXPECT(OK,EncoderTm4c123_Init(&q,&qc)); Origin(&q,q_side,0U,0U);
    MockHwreg_Write(Base(q_side)+QEI_O_CTL,0U);
    EXPECT(IO,EncoderTm4c123_Sample(&q,DT,&sample)); AssertUnchanged();
}

/* UT-ENCODER-013 */
static void TestIsolationAndCleanupRetry(void) {
    mock.port_d.output=GPIO_PIN_2; mock.port_c.output=GPIO_PIN_0; mock.port_f.output=GPIO_PIN_1;
    InitBoth(); Origin(&c,c_side,0U,0U); Origin(&q,q_side,0U,0U);
    Phase(c_side)->ready=false;
    const size_t before=mock.count;
    EXPECT(IO,EncoderTm4c123_Deinit(&c)); TEST_ASSERT_EQUAL_UINT32(before,mock.count);
    EXPECT(BUSY,EncoderTm4c123_Init(&other,&cc));
    Phase(c_side)->ready=true;
    Direction()->ready=false;
    EXPECT(IO,EncoderTm4c123_Deinit(&c)); TEST_ASSERT_EQUAL_UINT32(before,mock.count);
    Direction()->ready=true;
    Qei(c_side)->reset_stuck=true;
    EXPECT(IO,EncoderTm4c123_Deinit(&c));
    Qei(c_side)->reset_stuck=false;
    EXPECT(OK,EncoderTm4c123_Deinit(&c));
    TEST_ASSERT_BITS_LOW(DirMask(),Direction()->output);
    TEST_ASSERT_BITS_HIGH(DirMask(),Direction()->input);
    TEST_ASSERT_BITS_HIGH(GPIO_PIN_2,mock.port_d.output);
    TEST_ASSERT_BITS_HIGH(GPIO_PIN_0,mock.port_c.output);
    TEST_ASSERT_BITS_HIGH(GPIO_PIN_1,mock.port_f.output);
    TEST_ASSERT_EQUAL_UINT32(1U,Qei(q_side)->resets);
    MockQei_Advance(Base(q_side),5);
    EXPECT(OK,EncoderTm4c123_Sample(&q,DT,&sample));
    AssertSample(5,5,DT,DT,40U,ENCODER_DIRECTION_MEASURED);
}
static void TestPd7AlreadyCommittedAndUnlocked(void) {
    const uint32_t lock=GPIO_PORTD_BASE+GPIO_O_LOCK, cr=GPIO_PORTD_BASE+GPIO_O_CR;
    MockHwreg_Write(lock,GPIO_LOCK_KEY);
    MockHwreg_Write(cr,0xffU);
    MockHwreg_Write(lock,GPIO_LOCK_KEY);
    InitBoth();
    TEST_ASSERT_EQUAL_HEX32(0xffU,MockHwreg_Read(cr));
    TEST_ASSERT_EQUAL_HEX32(GPIO_LOCK_UNLOCKED,MockHwreg_Read(lock));
    EXPECT(OK,EncoderTm4c123_Deinit(&c)); EXPECT(OK,EncoderTm4c123_Deinit(&q));
    TEST_ASSERT_EQUAL_HEX32(0xffU,MockHwreg_Read(cr));
    TEST_ASSERT_EQUAL_HEX32(GPIO_LOCK_UNLOCKED,MockHwreg_Read(lock));
}

static void TestMetadataContract(void) {
    EncoderTm4c123Info info = {
        .side = ENCODER_SIDE_COUNT, .mode = ENCODER_MODE_QUADRATURE,
        .hint = ENCODER_HINT_NONE
    };
    EXPECT(INVALID, EncoderTm4c123_GetInfo(NULL, &info));
    EXPECT(INVALID, EncoderTm4c123_GetInfo(&c, NULL));
    EXPECT(UNOWNED, EncoderTm4c123_GetInfo(&c, &info));
    EXPECT(ENCODER_SIDE_COUNT, info.side);
    InitBoth();
    const size_t before = mock.count;
    EXPECT(OK, EncoderTm4c123_GetInfo(&c, &info));
    EXPECT(c_side, info.side);
    EXPECT(ENCODER_MODE_CLOCK_DIRECTION, info.mode);
    EXPECT(ENCODER_HINT_FORWARD, info.hint);
    EXPECT(OK, EncoderTm4c123_GetInfo(&q, &info));
    EXPECT(q_side, info.side);
    EXPECT(ENCODER_MODE_QUADRATURE, info.mode);
    EXPECT(ENCODER_HINT_NONE, info.hint);
    TEST_ASSERT_EQUAL_UINT64(before, mock.count);
    Origin(&q, q_side, 0U, 0U);
    Qei(q_side)->ready = false;
    EXPECT(IO, EncoderTm4c123_Sample(&q, DT, &sample));
    EXPECT(FAULT, EncoderTm4c123_GetInfo(&q, &info));
    EXPECT(q_side, info.side);
    EXPECT(ENCODER_MODE_QUADRATURE, info.mode);
    EXPECT(ENCODER_HINT_NONE, info.hint);
}

int EncoderCases_Run(EncoderSide clock_direction_side) {
    c_side=clock_direction_side;
    q_side=c_side==ENCODER_SIDE_RIGHT ? ENCODER_SIDE_LEFT:ENCODER_SIDE_RIGHT;
    UNITY_BEGIN();
    RUN_TEST(TestInitMappingOrderAndCopiedConfig);
    RUN_TEST(TestInvalidAndUnsupported);
    RUN_TEST(TestOwnershipPrecedenceAndReuse);
    RUN_TEST(TestClockTimeoutsAndLastPoll);
    RUN_TEST(TestInitResetAndEnableFailure);
    RUN_TEST(TestOriginEarlyAndExactMinimum);
    RUN_TEST(TestSignedWrapZeroAndInverted);
    RUN_TEST(TestOneCountWrapAndHalfRange);
    RUN_TEST(TestTimeLossAndNewOrigin);
    RUN_TEST(TestRateCeilAndExcessBothSigns);
    RUN_TEST(TestMaximumUnambiguousConfig);
    RUN_TEST(TestAccumulatorLimitsWhiteBox);
    RUN_TEST(TestScalingAcrossCalibrationValues);
    RUN_TEST(TestHintPolarityIdempotenceAndMode);
    RUN_TEST(TestForwardHighHint);
    RUN_TEST(TestHintWithUnexpectedDisabledQei);
    RUN_TEST(TestRawErrorsBeforeAndAfterRead);
    RUN_TEST(TestRuntimeReadinessAndEnableLoss);
    RUN_TEST(TestIsolationAndCleanupRetry);
    RUN_TEST(TestPd7AlreadyCommittedAndUnlocked);
    RUN_TEST(TestMetadataContract);
    return UNITY_END();
}
