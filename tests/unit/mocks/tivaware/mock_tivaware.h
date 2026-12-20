#ifndef LITTLEBOT_MOCK_TIVAWARE_H
#define LITTLEBOT_MOCK_TIVAWARE_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
typedef enum { MOCK_GATE, MOCK_STOP, MOCK_GPIO_WRITE, MOCK_GPIO_OUTPUT, MOCK_MUX, MOCK_PWM_PIN, MOCK_START, MOCK_PERIOD, MOCK_WIDTH, MOCK_CONFIG, MOCK_DEADBAND, MOCK_PERIPHERAL_ENABLE, MOCK_PWM_GET, MOCK_PWM_SET,
    MOCK_PWM_ENABLE, MOCK_PWM_DISABLE, MOCK_PWM_INIT, MOCK_PWM_DEINIT } MockEvent;
typedef struct {
    bool ready;
    uint32_t polls, ready_after, enables, value, output, pwm;
} MockGpioPort;
typedef struct {
    bool gpio_ready, pwm_ready, bad_period;
    uint32_t gpio_polls, pwm_polls, clock, gpio_value, gpio_pwm;
    uint32_t mux4, mux5;
    MockGpioPort port_d, port_e;
    size_t count;
    struct { MockEvent event; uint32_t arg; uint32_t value; uint32_t gates; uint32_t ctl;
        uint32_t base;
        float duty;
        int status;
        uint32_t actions_a, actions_b, compare_a, compare_b;
    } log[256];
} MockTivaware;
extern MockTivaware mock;
void MockTivaware_Reset(void);
void MockTivaware_Record(MockEvent event, uint32_t arg, uint32_t value);
void MockTivaware_RecordGpio(MockEvent event, uint32_t base, uint32_t pins, uint32_t value);
#endif
