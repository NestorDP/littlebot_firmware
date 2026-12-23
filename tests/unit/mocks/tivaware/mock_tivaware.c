#include "mock_tivaware.h"
#include "mock_hwreg.h"
#include "unity.h"
#include "inc/hw_memmap.h"
#include "inc/hw_pwm.h"
MockTivaware mock;
void MockTivaware_Reset(void) {
    mock = (MockTivaware){.gpio_ready=true,.pwm_ready=true,.port_c={.ready=true},.port_d={.ready=true},.port_e={.ready=true},.port_f={.ready=true},.qei0={.ready=true},.qei1={.ready=true}};
    MockHwreg_Reset();
}
void MockTivaware_Record(MockEvent event, uint32_t arg, uint32_t value) {
    TEST_ASSERT_TRUE(mock.count < 256U);
    size_t i = mock.count++;
    mock.log[i].base=0U; mock.log[i].duty=0.0F; mock.log[i].status=0;
    mock.log[i].event=event; mock.log[i].arg=arg; mock.log[i].value=value;
    mock.log[i].gates=MockHwreg_Read(PWM0_BASE+PWM_O_ENABLE);
    mock.log[i].ctl=MockHwreg_Read(PWM0_BASE+PWM_O_1_CTL);
    mock.log[i].actions_a=MockHwreg_Read(PWM0_BASE+PWM_O_1_GENA);
    mock.log[i].actions_b=MockHwreg_Read(PWM0_BASE+PWM_O_1_GENB);
    mock.log[i].compare_a=MockHwreg_Read(PWM0_BASE+PWM_O_1_CMPA);
    mock.log[i].compare_b=MockHwreg_Read(PWM0_BASE+PWM_O_1_CMPB);
}


void MockTivaware_RecordGpio(MockEvent event, uint32_t base, uint32_t pins, uint32_t value) {
    MockTivaware_Record(event, pins, value);
    mock.log[mock.count - 1U].base = base;
}

MockGpioPort *MockTivaware_Port(uint32_t base) {
    switch (base) {
        case GPIO_PORTC_BASE: return &mock.port_c;
        case GPIO_PORTD_BASE: return &mock.port_d;
        case GPIO_PORTE_BASE: return &mock.port_e;
        case GPIO_PORTF_BASE: return &mock.port_f;
        default: TEST_FAIL_MESSAGE("Unsupported GPIO port"); return NULL;
    }
}
MockQei *MockTivaware_Qei(uint32_t base) {
    TEST_ASSERT_TRUE(base == QEI0_BASE || base == QEI1_BASE);
    return base == QEI0_BASE ? &mock.qei0 : &mock.qei1;
}
