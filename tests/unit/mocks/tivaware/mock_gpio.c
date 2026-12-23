#include "mock_tivaware.h"
#include "mock_hwreg.h"
#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"
#include "inc/hw_gpio.h"
#include "inc/hw_memmap.h"
#include "unity.h"

static void CheckPd7(uint32_t base, uint8_t pins) {
    if (base == GPIO_PORTD_BASE && (pins & GPIO_PIN_7) != 0U) {
        TEST_ASSERT_BITS_HIGH(GPIO_PIN_7, MockHwreg_Read(base + GPIO_O_CR));
    }
}

void GPIOPinWrite(uint32_t base, uint8_t pins, uint8_t value) {
    uint32_t *latch = base == GPIO_PORTB_BASE ? &mock.gpio_value : &MockTivaware_Port(base)->value;
    *latch = (*latch & ~(uint32_t)pins) | ((uint32_t)value & pins);
    MockTivaware_RecordGpio(MOCK_GPIO_WRITE, base, pins, value);
}

void GPIOPinTypeGPIOOutput(uint32_t base, uint8_t pins) {
    if (base == GPIO_PORTB_BASE) {
        mock.gpio_pwm &= ~(uint32_t)pins;
    } else {
        CheckPd7(base, pins);
        MockGpioPort *port = MockTivaware_Port(base);
        port->output |= (uint32_t)pins;
        port->pwm &= ~(uint32_t)pins;
        port->qei &= ~(uint32_t)pins;
        port->input &= ~(uint32_t)pins;
    }
    MockTivaware_RecordGpio(MOCK_GPIO_OUTPUT, base, pins, 0U);
}

void GPIOPinTypeGPIOInput(uint32_t base, uint8_t pins) {
    CheckPd7(base, pins);
    MockGpioPort *port = MockTivaware_Port(base);
    port->output &= ~(uint32_t)pins;
    port->pwm &= ~(uint32_t)pins;
    port->qei &= ~(uint32_t)pins;
    port->input |= (uint32_t)pins;
    MockTivaware_RecordGpio(MOCK_GPIO_INPUT, base, pins, 0U);
}

void GPIOPinConfigure(uint32_t config) {
    switch (config) {
        case GPIO_PB4_M0PWM2: mock.mux4 = config; break;
        case GPIO_PB5_M0PWM3: mock.mux5 = config; break;
        case GPIO_PC5_PHA1: mock.port_c.mux_mask |= GPIO_PIN_5; break;
        case GPIO_PC6_PHB1: mock.port_c.mux_mask |= GPIO_PIN_6; break;
        case GPIO_PD6_PHA0: mock.port_d.mux_mask |= GPIO_PIN_6; break;
        case GPIO_PD7_PHB0:
            CheckPd7(GPIO_PORTD_BASE, GPIO_PIN_7);
            mock.port_d.mux_mask |= GPIO_PIN_7;
            break;
        default: TEST_FAIL_MESSAGE("Unsupported GPIO mux"); break;
    }
    MockTivaware_Record(MOCK_MUX,config,0U);
}

void GPIOPinTypePWM(uint32_t base, uint8_t pins) {
    TEST_ASSERT_EQUAL_HEX32(GPIO_PORTB_BASE,base);
    mock.gpio_pwm |= pins;
    MockTivaware_RecordGpio(MOCK_PWM_PIN,base,pins,0U);
}

void GPIOPinTypeQEI(uint32_t base, uint8_t pins) {
    TEST_ASSERT_TRUE(base == GPIO_PORTC_BASE || base == GPIO_PORTD_BASE);
    CheckPd7(base, pins);
    MockGpioPort *port = MockTivaware_Port(base);
    TEST_ASSERT_EQUAL_HEX32(pins, port->mux_mask & pins);
    port->qei |= pins;
    port->input &= ~(uint32_t)pins;
    port->output &= ~(uint32_t)pins;
    port->pwm &= ~(uint32_t)pins;
    MockTivaware_RecordGpio(MOCK_QEI_PIN,base,pins,0U);
}
