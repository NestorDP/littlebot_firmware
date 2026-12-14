#include "mock_tivaware.h"
#include "mock_hwreg.h"
#include "driverlib/pwm.h"
#include "inc/hw_memmap.h"
#include "inc/hw_pwm.h"
#include "unity.h"
#define REG(offset) (*MockHwreg_GetAddress(PWM0_BASE+(offset)))
static void Check(uint32_t base, uint32_t gen) { TEST_ASSERT_EQUAL_HEX32(PWM0_BASE,base); TEST_ASSERT_EQUAL_HEX32(PWM_GEN_1,gen); }
void PWMOutputState(uint32_t base,uint32_t bits,bool enable) {
    TEST_ASSERT_EQUAL_HEX32(PWM0_BASE,base);
    if(enable) { REG(PWM_O_ENABLE)|=bits; } else { REG(PWM_O_ENABLE)&=~bits; }
    MockTivaware_Record(MOCK_GATE,bits,enable?1U:0U);
}
void PWMGenDisable(uint32_t base,uint32_t gen) { Check(base,gen); REG(PWM_O_1_CTL)&=~(uint32_t)PWM_1_CTL_ENABLE; MockTivaware_Record(MOCK_STOP,gen,0U); }
void PWMGenEnable(uint32_t base,uint32_t gen) { Check(base,gen); REG(PWM_O_1_CTL)|=PWM_1_CTL_ENABLE; MockTivaware_Record(MOCK_START,gen,0U); }
void PWMGenConfigure(uint32_t base,uint32_t gen,uint32_t config) {
    Check(base,gen); REG(PWM_O_1_CTL)=(REG(PWM_O_1_CTL)&~UINT32_C(0x7fffe))|config;
    REG(PWM_O_1_GENA)=PWM_X_GENA_ACTCMPAU_ONE|PWM_X_GENA_ACTCMPAD_ZERO;
    REG(PWM_O_1_GENB)=PWM_X_GENB_ACTCMPBU_ONE|PWM_X_GENB_ACTCMPBD_ZERO;
    MockTivaware_Record(MOCK_CONFIG,gen,config);
}
void PWMDeadBandDisable(uint32_t base,uint32_t gen) { Check(base,gen); REG(PWM_O_1_DBCTL)&=~UINT32_C(1); MockTivaware_Record(MOCK_DEADBAND,gen,0U); }
void PWMGenPeriodSet(uint32_t base,uint32_t gen,uint32_t period) { Check(base,gen); TEST_ASSERT_TRUE(period>=4U && period<=131070U && period%2U==0U); REG(PWM_O_1_LOAD)=period/2U; MockTivaware_Record(MOCK_PERIOD,gen,period); }
uint32_t PWMGenPeriodGet(uint32_t base,uint32_t gen) { Check(base,gen); return REG(PWM_O_1_LOAD)*2U+(mock.bad_period?2U:0U); }
void PWMPulseWidthSet(uint32_t base,uint32_t output,uint32_t width) {
    TEST_ASSERT_EQUAL_HEX32(PWM0_BASE,base); TEST_ASSERT_TRUE(output==PWM_OUT_2 || output==PWM_OUT_3);
    TEST_ASSERT_TRUE(width>=2U && width%2U==0U && width/2U<REG(PWM_O_1_LOAD));
    REG(output==PWM_OUT_2?PWM_O_1_CMPA:PWM_O_1_CMPB)=REG(PWM_O_1_LOAD)-width/2U;
    MockTivaware_Record(MOCK_WIDTH,output,width);
}
void PWMOutputInvert(uint32_t base,uint32_t bits,bool invert) { TEST_ASSERT_EQUAL_HEX32(PWM0_BASE,base); if(invert){REG(PWM_O_INVERT)|=bits;}else{REG(PWM_O_INVERT)&=~bits;} }
void PWMOutputFaultLevel(uint32_t base,uint32_t bits,bool high) { TEST_ASSERT_EQUAL_HEX32(PWM0_BASE,base); if(high){REG(PWM_O_FAULTVAL)|=bits;}else{REG(PWM_O_FAULTVAL)&=~bits;} }
