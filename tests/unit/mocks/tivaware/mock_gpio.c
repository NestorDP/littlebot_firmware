#include "mock_tivaware.h"
#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"
#include "inc/hw_memmap.h"
#include "unity.h"
static MockGpioPort *DirectionPort(uint32_t base) {
    TEST_ASSERT_TRUE(base == GPIO_PORTD_BASE || base == GPIO_PORTE_BASE);
    return base == GPIO_PORTD_BASE ? &mock.port_d : &mock.port_e;
}

void GPIOPinWrite(uint32_t base, uint8_t pins, uint8_t value) {
    uint32_t *latch = base == GPIO_PORTB_BASE ? &mock.gpio_value : &DirectionPort(base)->value;
    *latch = (*latch & ~(uint32_t)pins) | ((uint32_t)value & pins);
    MockTivaware_RecordGpio(MOCK_GPIO_WRITE, base, pins, value);
}

void GPIOPinTypeGPIOOutput(uint32_t base, uint8_t pins) {
    if (base == GPIO_PORTB_BASE) {
        mock.gpio_pwm &= ~(uint32_t)pins;
    } else {
        MockGpioPort *port = DirectionPort(base);
        port->output |= (uint32_t)pins;
        port->pwm &= ~(uint32_t)pins;
    }
    MockTivaware_RecordGpio(MOCK_GPIO_OUTPUT, base, pins, 0U);
}
void GPIOPinConfigure(uint32_t config) {
    if (config == GPIO_PB4_M0PWM2) { mock.mux4=config; }
    else { TEST_ASSERT_EQUAL_HEX32(GPIO_PB5_M0PWM3,config); mock.mux5=config; }
    MockTivaware_Record(MOCK_MUX,config,0U);
}
void GPIOPinTypePWM(uint32_t base, uint8_t pins) {
    TEST_ASSERT_EQUAL_HEX32(GPIO_PORTB_BASE,base);
    mock.gpio_pwm |= pins;
    MockTivaware_RecordGpio(MOCK_PWM_PIN,base,pins,0U);
}
