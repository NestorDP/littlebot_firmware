#include "pwm_tm4c123_fixture.h"
#include <math.h>
#include <stddef.h>
void setUp(void) { PwmFixture_Setup(); }
void tearDown(void) { PwmFixture_Teardown(); }
static void TestStartupOrdering(void) {
    PwmFixture_Init(25000U); size_t stop=256U, gpio=256U, period=256U, mux=256U, start=256U;
    for(size_t i=0U;i<mock.count;i++){switch(mock.log[i].event){case MOCK_STOP:stop=i;break;case MOCK_GPIO_OUTPUT:gpio=i;break;case MOCK_PERIOD:period=i;break;case MOCK_PWM_PIN:mux=i;break;case MOCK_START:start=i;break;default:break;}}
    TEST_ASSERT_TRUE(stop<gpio && gpio<period && period<mux && mux<start && start<mock.count); TEST_ASSERT_EQUAL_UINT32(0U,mock.log[start].gates&12U); TEST_ASSERT_EQUAL_UINT32(0x2BAU,mock.log[mux].ctl&0xFFFFU);
}
static void TestShutdownOrdering(void) {
    PwmFixture_Init(25000U); STATUS(OK,PwmTm4c123_SetDutyCycle(&pwm,A,1.0F)); STATUS(OK,PwmTm4c123_EnableChannel(&pwm,A)); mock.count=0U; STATUS(OK,PwmTm4c123_Deinit(&pwm));
    TEST_ASSERT_TRUE(mock.count>=5U); TEST_ASSERT_EQUAL_INT(MOCK_GATE,mock.log[0].event); TEST_ASSERT_EQUAL_INT(MOCK_GATE,mock.log[1].event); TEST_ASSERT_EQUAL_INT(MOCK_STOP,mock.log[2].event); TEST_ASSERT_EQUAL_UINT32(0U,mock.log[2].gates&12U); TEST_ASSERT_EQUAL_INT(MOCK_GPIO_WRITE,mock.log[3].event); TEST_ASSERT_EQUAL_INT(MOCK_GPIO_OUTPUT,mock.log[4].event);
}
int main(void) { UNITY_BEGIN();
    RUN_TEST(TestStartupOrdering);
    RUN_TEST(TestShutdownOrdering);
    return UNITY_END();
}
