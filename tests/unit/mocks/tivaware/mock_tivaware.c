#include "mock_tivaware.h"
#include "mock_hwreg.h"
#include "unity.h"
#include "inc/hw_memmap.h"
#include "inc/hw_pwm.h"
MockTivaware mock;
void MockTivaware_Reset(void) {
    mock = (MockTivaware){.gpio_ready=true,.pwm_ready=true};
    MockHwreg_Reset();
}
void MockTivaware_Record(MockEvent event, uint32_t arg, uint32_t value) {
    TEST_ASSERT_TRUE(mock.count < 256U);
    size_t i = mock.count++;
    mock.log[i].event=event; mock.log[i].arg=arg; mock.log[i].value=value;
    mock.log[i].gates=MockHwreg_Read(PWM0_BASE+PWM_O_ENABLE);
    mock.log[i].ctl=MockHwreg_Read(PWM0_BASE+PWM_O_1_CTL);
}
