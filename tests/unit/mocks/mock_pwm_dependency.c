#include "mock_pwm_dependency.h"

#include "unity.h"

static PwmTm4c123 *owner;
static MockPwmFailure failures[8];
static size_t failure_count;

void MockPwmDependency_Reset(PwmTm4c123 *root) {
    owner = root;
    *root = (PwmTm4c123){.initialized = true, .config = {.period_ticks = 25000U}};
    failure_count = 0U;
}

void MockPwmDependency_ClearFailures(void) {
    failure_count = 0U;
}

void MockPwmDependency_Fail(MockPwmFailure failure) {
    TEST_ASSERT_TRUE(failure_count < sizeof(failures) / sizeof(failures[0]));
    failures[failure_count++] = failure;
}

static PwmTm4c123Status Check(const PwmTm4c123 *self, PwmTm4c123Channel channel,
                             MockEvent operation, bool valid) {
    if (!valid || self == NULL ||
        (channel != PWM_TM4C123_CHANNEL_2 && channel != PWM_TM4C123_CHANNEL_3)) {
        return PWM_TM4C123_ERROR_INVALID_ARGUMENT;
    }
    if (self != owner || !self->initialized) {
        return PWM_TM4C123_ERROR_NOT_INITIALIZED;
    }
    for (size_t i = 0U; i < failure_count; ++i) {
        MockPwmFailure *f = &failures[i];
        if (f->operation == operation && f->remaining > 0U) {
            if (f->skip > 0U) {
                --f->skip;
                return PWM_TM4C123_OK;
            }
            --f->remaining;
            return f->status;
        }
    }
    return PWM_TM4C123_OK;
}

static void Record(MockEvent event, PwmTm4c123Channel channel, float duty,
                   PwmTm4c123Status status) {
    MockTivaware_Record(event, (uint32_t)channel, 0U);
    mock.log[mock.count - 1U].duty = duty;
    mock.log[mock.count - 1U].status = (int)status;
}

PwmTm4c123Status PwmTm4c123_GetDutyCycle(const PwmTm4c123 *self, PwmTm4c123Channel channel,
                                       float *duty) {
    PwmTm4c123Status status = Check(self, channel, MOCK_PWM_GET, duty != NULL);
    if (status == PWM_TM4C123_OK) {
        *duty = self->duty_cycle[channel];
    }
    Record(MOCK_PWM_GET, channel, status == PWM_TM4C123_OK ? *duty : 0.0F, status);
    return status;
}

PwmTm4c123Status PwmTm4c123_SetDutyCycle(PwmTm4c123 *self, PwmTm4c123Channel channel,
                                       float duty) {
    PwmTm4c123Status status = Check(self, channel, MOCK_PWM_SET, duty >= 0.0F && duty <= 1.0F);
    if (status == PWM_TM4C123_OK) {
        self->duty_cycle[channel] = duty;
    }
    Record(MOCK_PWM_SET, channel, duty, status);
    return status;
}

PwmTm4c123Status PwmTm4c123_EnableChannel(PwmTm4c123 *self, PwmTm4c123Channel channel) {
    PwmTm4c123Status status = Check(self, channel, MOCK_PWM_ENABLE, true);
    if (status == PWM_TM4C123_OK) {
        self->channel_enabled[channel] = true;
    }
    Record(MOCK_PWM_ENABLE, channel, 0.0F, status);
    return status;
}

PwmTm4c123Status PwmTm4c123_DisableChannel(PwmTm4c123 *self, PwmTm4c123Channel channel) {
    PwmTm4c123Status status = Check(self, channel, MOCK_PWM_DISABLE, true);
    if (status == PWM_TM4C123_OK) {
        self->channel_enabled[channel] = false;
    }
    Record(MOCK_PWM_DISABLE, channel, 0.0F, status);
    return status;
}

PwmTm4c123Status PwmTm4c123_Init(PwmTm4c123 *self, const PwmTm4c123Config *config) {
    (void)self;
    (void)config;
    TEST_FAIL_MESSAGE("Motor must not initialize the borrowed PWM root");
    return PWM_TM4C123_ERROR_IO;
}

PwmTm4c123Status PwmTm4c123_Deinit(PwmTm4c123 *self) {
    (void)self;
    TEST_FAIL_MESSAGE("Motor must not deinitialize the borrowed PWM root");
    return PWM_TM4C123_ERROR_IO;
}
