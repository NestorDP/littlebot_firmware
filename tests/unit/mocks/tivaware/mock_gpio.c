#include "mock_tivaware.h"
#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"
#include "inc/hw_memmap.h"
#include "unity.h"
void GPIOPinWrite(uint32_t base, uint8_t pins, uint8_t value) {
    TEST_ASSERT_EQUAL_HEX32(GPIO_PORTB_BASE,base);
    mock.gpio_value=(mock.gpio_value & ~(uint32_t)pins) | ((uint32_t)value & pins);
    MockTivaware_Record(MOCK_GPIO_WRITE,pins,value);
}
void GPIOPinTypeGPIOOutput(uint32_t base, uint8_t pins) {
    TEST_ASSERT_EQUAL_HEX32(GPIO_PORTB_BASE,base);
    mock.gpio_pwm &= ~(uint32_t)pins;
    MockTivaware_Record(MOCK_GPIO_OUTPUT,pins,0U);
}
void GPIOPinConfigure(uint32_t config) {
    if (config == GPIO_PB4_M0PWM2) { mock.mux4=config; }
    else { TEST_ASSERT_EQUAL_HEX32(GPIO_PB5_M0PWM3,config); mock.mux5=config; }
    MockTivaware_Record(MOCK_MUX,config,0U);
}
void GPIOPinTypePWM(uint32_t base, uint8_t pins) {
    TEST_ASSERT_EQUAL_HEX32(GPIO_PORTB_BASE,base);
    mock.gpio_pwm |= pins;
    MockTivaware_Record(MOCK_PWM_PIN,pins,0U);
}
