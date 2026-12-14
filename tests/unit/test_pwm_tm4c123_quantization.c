#include "pwm_tm4c123_fixture.h"
#include <math.h>
#include <stddef.h>
void setUp(void) { PwmFixture_Setup(); }
void tearDown(void) { PwmFixture_Teardown(); }
static void TestQuantizationBothChannels(void) {
    const uint32_t periods[]={4U,25000U,131068U,131070U};
    const float duties[]={-0.0F,0.0F,0.25F,0.5F,0.75F,1.0F};
    for(size_t i=0U;i<sizeof periods/sizeof periods[0];i++) {
        PwmFixture_Init(periods[i]);
        for(unsigned c=0U;c<2U;c++) {
            PwmTm4c123Channel channel=c==0U?A:B; uint32_t mask=c==0U?4U:8U;
            STATUS(OK,PwmTm4c123_EnableChannel(&pwm,channel));
            float edge=1.0F/(float)periods[i];
            float boundaries[]={nextafterf(edge,0.0F),edge,nextafterf(edge,1.0F),nextafterf(1.0F-edge,0.0F),1.0F-edge,nextafterf(1.0F-edge,1.0F)};
            for(size_t j=0U;j<12U;j++) {
                float d=j<6U?duties[j]:boundaries[j-6U];
                mock.count=0U; STATUS(OK,PwmTm4c123_SetDutyCycle(&pwm,channel,d));
                uint32_t q=(uint32_t)round((double)d*(double)(periods[i]/2U));
                uint32_t action=REG(c==0U?PWM_O_1_GENA:PWM_O_1_GENB);
                if(q==0U){TEST_ASSERT_EQUAL_UINT32(0U,REG(PWM_O_ENABLE)&mask); TEST_ASSERT_EQUAL_HEX32(0xAU,action);}
                else if(q==periods[i]/2U){TEST_ASSERT_EQUAL_UINT32(mask,REG(PWM_O_ENABLE)&mask); TEST_ASSERT_EQUAL_HEX32(0xFU,action);}
                else {TEST_ASSERT_EQUAL_UINT32(mask,REG(PWM_O_ENABLE)&mask); TEST_ASSERT_EQUAL_UINT32(periods[i]/2U-q,REG(c==0U?PWM_O_1_CMPA:PWM_O_1_CMPB)); TEST_ASSERT_EQUAL_HEX32(c==0U?0xB0U:0xB00U,action);}
            }
        }
        STATUS(OK,PwmTm4c123_Deinit(&pwm));
    }
}
int main(void) { UNITY_BEGIN();
    RUN_TEST(TestQuantizationBothChannels);
    return UNITY_END();
}
