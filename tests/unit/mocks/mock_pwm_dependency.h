#ifndef LITTLEBOT_MOCK_PWM_DEPENDENCY_H
#define LITTLEBOT_MOCK_PWM_DEPENDENCY_H

#include "littlebot_hal/hardware_driver/pwm_tm4c123_tivaware.h"
#include "mock_tivaware.h"

typedef struct {
    MockEvent operation;
    PwmTm4c123Status status;
    unsigned int skip;
    unsigned int remaining;
} MockPwmFailure;

/* Unit tests only: synthetic failures before any state mutation. */
void MockPwmDependency_Reset(PwmTm4c123 *root);
void MockPwmDependency_Fail(MockPwmFailure failure);
void MockPwmDependency_ClearFailures(void);

#endif
