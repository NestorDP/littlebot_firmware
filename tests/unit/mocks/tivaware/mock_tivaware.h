#ifndef LITTLEBOT_MOCK_TIVAWARE_H
#define LITTLEBOT_MOCK_TIVAWARE_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
typedef enum { MOCK_GATE, MOCK_STOP, MOCK_GPIO_WRITE, MOCK_GPIO_OUTPUT, MOCK_MUX, MOCK_PWM_PIN, MOCK_START, MOCK_PERIOD, MOCK_WIDTH, MOCK_CONFIG, MOCK_DEADBAND } MockEvent;
typedef struct {
    bool gpio_ready, pwm_ready, bad_period;
    uint32_t gpio_polls, pwm_polls, clock, gpio_value, gpio_pwm;
    uint32_t mux4, mux5;
    size_t count;
    struct { MockEvent event; uint32_t arg; uint32_t value; uint32_t gates; uint32_t ctl; } log[256];
} MockTivaware;
extern MockTivaware mock;
void MockTivaware_Reset(void);
void MockTivaware_Record(MockEvent event, uint32_t arg, uint32_t value);
#endif
