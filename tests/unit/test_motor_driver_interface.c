#include "littlebot_hal/interface/motor_driver.h"
#include "unity.h"
#include <math.h>

typedef struct {
    MotorDriverStatus response;
    float effort;
    uint32_t calls;
    MotorDriverDirectionHint hint;
} FakeMotor;

static FakeMotor a,b;
static MotorDriver view_a,view_b;
static MotorDriverStatus Set(void *ctx,float effort) {
    FakeMotor *f=ctx; f->calls++; f->effort=effort; return f->response;
}
static MotorDriverStatus Get(const void *ctx,float *effort) {
    const FakeMotor *f=ctx; *effort=f->effort; return f->response;
}
static MotorDriverStatus Stop(void *ctx) {
    return Set(ctx,0.0F);
}
static MotorDriverStatus Sample(void *ctx,uint64_t now,MotorDriverSample *sample) {
    FakeMotor *f=ctx; f->calls++;
    *sample=(MotorDriverSample){.position_counts=11,.delta_counts=-2,.timestamp_us=now,
        .elapsed_us=1000U,.position_rad=1.5F,.velocity_rad_s=-2.0F,
        .direction_source=MOTOR_DRIVER_DIRECTION_MEASURED};
    return f->response;
}
static MotorDriverStatus Hint(void *ctx,MotorDriverDirectionHint hint) {
    FakeMotor *f=ctx; f->calls++; f->hint=hint; return f->response;
}
static const MotorDriverOps ops={.set_effort=Set,.get_effort=Get,.stop=Stop,
    .sample=Sample,.set_direction_hint=Hint};
#define EXPECT(expected, op) TEST_ASSERT_EQUAL_INT(expected,(op))
void setUp(void) {
    a=(FakeMotor){0}; b=(FakeMotor){0}; view_a=(MotorDriver){0}; view_b=(MotorDriver){0};
}
void tearDown(void) {}
static void TestBindingAndIndependentDispatch(void) {
    EXPECT(MOTOR_DRIVER_OK,MotorDriver_Bind(&view_a,&ops,&a));
    EXPECT(MOTOR_DRIVER_OK,MotorDriver_Bind(&view_b,&ops,&b));
    EXPECT(MOTOR_DRIVER_ERROR_ALREADY_INITIALIZED,MotorDriver_Bind(&view_a,&ops,&b));
    EXPECT(MOTOR_DRIVER_OK,MotorDriver_SetEffort(&view_a,-0.7F));
    EXPECT(MOTOR_DRIVER_OK,MotorDriver_SetEffort(&view_b,0.25F));
    float effort;
    EXPECT(MOTOR_DRIVER_OK,MotorDriver_GetEffort(&view_a,&effort));
    TEST_ASSERT_FLOAT_WITHIN(0.00001F,-0.7F,effort);
    EXPECT(MOTOR_DRIVER_OK,MotorDriver_Stop(&view_a));
    TEST_ASSERT_FLOAT_WITHIN(0.00001F,0.25F,b.effort);
    EXPECT(MOTOR_DRIVER_OK,MotorDriver_SetDirectionHint(&view_b,MOTOR_DRIVER_HINT_REVERSE));
    EXPECT(MOTOR_DRIVER_HINT_REVERSE,b.hint);
    MotorDriverSample sample;
    EXPECT(MOTOR_DRIVER_OK,MotorDriver_Sample(&view_a,12345678901ULL,&sample));
    TEST_ASSERT_EQUAL_INT64(11,sample.position_counts);
    TEST_ASSERT_EQUAL_INT32(-2,sample.delta_counts);
    TEST_ASSERT_EQUAL_UINT64(12345678901ULL,sample.timestamp_us);
    EXPECT(MOTOR_DRIVER_OK,MotorDriver_Unbind(&view_a));
    EXPECT(MOTOR_DRIVER_ERROR_NOT_INITIALIZED,MotorDriver_SetEffort(&view_a,0.5F));
    EXPECT(MOTOR_DRIVER_OK,MotorDriver_SetEffort(&view_b,0.5F));
}
static void TestArgumentsAndNoDispatch(void) {
    MotorDriverOps invalid=ops; invalid.sample=NULL;
    EXPECT(MOTOR_DRIVER_ERROR_INVALID_ARGUMENT,MotorDriver_Bind(NULL,&ops,&a));
    EXPECT(MOTOR_DRIVER_ERROR_INVALID_ARGUMENT,MotorDriver_Bind(&view_a,NULL,&a));
    EXPECT(MOTOR_DRIVER_ERROR_INVALID_ARGUMENT,MotorDriver_Bind(&view_a,&invalid,&a));
    EXPECT(MOTOR_DRIVER_ERROR_INVALID_ARGUMENT,MotorDriver_Bind(&view_a,&ops,NULL));
    EXPECT(MOTOR_DRIVER_ERROR_NOT_INITIALIZED,MotorDriver_Unbind(&view_a));
    EXPECT(MOTOR_DRIVER_ERROR_INVALID_ARGUMENT,MotorDriver_Stop(NULL));
    EXPECT(MOTOR_DRIVER_OK,MotorDriver_Bind(&view_a,&ops,&a));
    EXPECT(MOTOR_DRIVER_ERROR_INVALID_ARGUMENT,MotorDriver_SetEffort(&view_a,NAN));
    EXPECT(MOTOR_DRIVER_ERROR_INVALID_ARGUMENT,MotorDriver_SetEffort(&view_a,INFINITY));
    EXPECT(MOTOR_DRIVER_ERROR_INVALID_ARGUMENT,MotorDriver_SetEffort(&view_a,-2.0F));
    EXPECT(MOTOR_DRIVER_ERROR_INVALID_ARGUMENT,MotorDriver_Sample(&view_a,0U,NULL));
    EXPECT(MOTOR_DRIVER_ERROR_INVALID_ARGUMENT,MotorDriver_GetEffort(&view_a,NULL));
    EXPECT(MOTOR_DRIVER_ERROR_INVALID_ARGUMENT,MotorDriver_SetDirectionHint(&view_a,(MotorDriverDirectionHint)99));
    TEST_ASSERT_EQUAL_UINT32(0U,a.calls);
}
static void TestOutputUnchangedAndStatusPropagation(void) {
    EXPECT(MOTOR_DRIVER_OK,MotorDriver_Bind(&view_a,&ops,&a));
    const MotorDriverStatus failures[]={MOTOR_DRIVER_ERROR_NOT_READY,MOTOR_DRIVER_ERROR_DATA_LOSS,
        MOTOR_DRIVER_ERROR_FAULTED,MOTOR_DRIVER_ERROR_IO,MOTOR_DRIVER_ERROR_UNSUPPORTED,
        MOTOR_DRIVER_ERROR_FEEDBACK,MOTOR_DRIVER_ERROR_ACTUATION};
    for (size_t i=0U;i<sizeof(failures)/sizeof(failures[0]);++i) {
        a.response=failures[i];
        MotorDriverSample sample={.position_counts=999,.velocity_rad_s=99.0F};
        float effort=9.0F;
        EXPECT(failures[i],MotorDriver_Sample(&view_a,1000U,&sample));
        EXPECT(failures[i],MotorDriver_GetEffort(&view_a,&effort));
        TEST_ASSERT_EQUAL_INT64(999,sample.position_counts);
        TEST_ASSERT_FLOAT_WITHIN(0.00001F,99.0F,sample.velocity_rad_s);
        TEST_ASSERT_FLOAT_WITHIN(0.00001F,9.0F,effort);
        EXPECT(failures[i],MotorDriver_Stop(&view_a));
        EXPECT(failures[i],MotorDriver_SetDirectionHint(&view_a,MOTOR_DRIVER_HINT_FORWARD));
    }
}
static void TestUnboundAndIncompleteTables(void) {
    MotorDriverSample sample = {.position_counts = 123};
    float effort = 4.0F;
    EXPECT(MOTOR_DRIVER_ERROR_NOT_INITIALIZED, MotorDriver_GetEffort(&view_a, &effort));
    EXPECT(MOTOR_DRIVER_ERROR_NOT_INITIALIZED, MotorDriver_Stop(&view_a));
    EXPECT(MOTOR_DRIVER_ERROR_NOT_INITIALIZED, MotorDriver_Sample(&view_a, 0U, &sample));
    EXPECT(MOTOR_DRIVER_ERROR_NOT_INITIALIZED,
           MotorDriver_SetDirectionHint(&view_a, MOTOR_DRIVER_HINT_FORWARD));
    TEST_ASSERT_EQUAL_INT64(123, sample.position_counts);
    TEST_ASSERT_FLOAT_WITHIN(0.00001F, 4.0F, effort);
    MotorDriverOps incomplete = ops;
    incomplete.set_effort = NULL;
    EXPECT(MOTOR_DRIVER_ERROR_INVALID_ARGUMENT, MotorDriver_Bind(&view_a, &incomplete, &a));
    incomplete = ops;
    incomplete.get_effort = NULL;
    EXPECT(MOTOR_DRIVER_ERROR_INVALID_ARGUMENT, MotorDriver_Bind(&view_a, &incomplete, &a));
    incomplete = ops;
    incomplete.stop = NULL;
    EXPECT(MOTOR_DRIVER_ERROR_INVALID_ARGUMENT, MotorDriver_Bind(&view_a, &incomplete, &a));
    incomplete = ops;
    incomplete.set_direction_hint = NULL;
    EXPECT(MOTOR_DRIVER_ERROR_INVALID_ARGUMENT, MotorDriver_Bind(&view_a, &incomplete, &a));
    /* Negative white-box test: invalid partial binding is rejected. */
    view_a.ops = &ops;
    EXPECT(MOTOR_DRIVER_ERROR_INVALID_ARGUMENT, MotorDriver_Bind(&view_a, &ops, &a));
    EXPECT(MOTOR_DRIVER_ERROR_INVALID_ARGUMENT, MotorDriver_Stop(&view_a));
}
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(TestBindingAndIndependentDispatch);
    RUN_TEST(TestArgumentsAndNoDispatch);
    RUN_TEST(TestOutputUnchangedAndStatusPropagation);
    RUN_TEST(TestUnboundAndIncompleteTables);
    return UNITY_END();
}
