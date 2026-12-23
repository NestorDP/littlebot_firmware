#include "littlebot_hal/hardware_driver/motor_tm4c123_adapter.h"

#include <stddef.h>

static MotorDriverStatus MapStatus(MotorTm4c123Status status) {
    switch (status) {
        case MOTOR_TM4C123_OK: return MOTOR_DRIVER_OK;
        case MOTOR_TM4C123_ERROR_INVALID_ARGUMENT: return MOTOR_DRIVER_ERROR_INVALID_ARGUMENT;
        case MOTOR_TM4C123_ERROR_NOT_INITIALIZED: return MOTOR_DRIVER_ERROR_NOT_INITIALIZED;
        case MOTOR_TM4C123_ERROR_ALREADY_INITIALIZED: return MOTOR_DRIVER_ERROR_ALREADY_INITIALIZED;
        case MOTOR_TM4C123_ERROR_BUSY: return MOTOR_DRIVER_ERROR_BUSY;
        case MOTOR_TM4C123_ERROR_IO: return MOTOR_DRIVER_ERROR_IO;
        case MOTOR_TM4C123_ERROR_PWM: return MOTOR_DRIVER_ERROR_ACTUATION;
        case MOTOR_TM4C123_ERROR_REVERSAL_REQUIRED: return MOTOR_DRIVER_ERROR_REVERSAL_REQUIRED;
        case MOTOR_TM4C123_ERROR_FAULTED: return MOTOR_DRIVER_ERROR_FAULTED;
        case MOTOR_TM4C123_ERROR_ENCODER: return MOTOR_DRIVER_ERROR_FEEDBACK;
        case MOTOR_TM4C123_ERROR_NOT_READY: return MOTOR_DRIVER_ERROR_NOT_READY;
        case MOTOR_TM4C123_ERROR_DATA_LOSS: return MOTOR_DRIVER_ERROR_DATA_LOSS;
        case MOTOR_TM4C123_ERROR_UNSUPPORTED: return MOTOR_DRIVER_ERROR_UNSUPPORTED;
        case MOTOR_TM4C123_ERROR_DIRECTION_HINT_REQUIRED:
            return MOTOR_DRIVER_ERROR_DIRECTION_HINT_REQUIRED;
        default: return MOTOR_DRIVER_ERROR_IO;
    }
}

static MotorDriverStatus SetEffort(void *context, float effort) {
    return MapStatus(MotorTm4c123_SetEffort(context, effort));
}

static MotorDriverStatus GetEffort(const void *context, float *effort) {
    return MapStatus(MotorTm4c123_GetEffort(context, effort));
}

static MotorDriverStatus Stop(void *context) {
    return MapStatus(MotorTm4c123_Stop(context));
}

static MotorDriverStatus Sample(void *context, uint64_t now_us, MotorDriverSample *sample) {
    EncoderTm4c123Sample encoder_sample;
    const MotorTm4c123Status status = MotorTm4c123_Sample(context, now_us, &encoder_sample);
    if (status != MOTOR_TM4C123_OK) {
        return MapStatus(status);
    }
    const MotorDriverSample next = {
        .position_counts = encoder_sample.position_counts,
        .delta_counts = encoder_sample.delta_counts,
        .timestamp_us = encoder_sample.timestamp_us,
        .elapsed_us = encoder_sample.elapsed_us,
        .position_rad = encoder_sample.position_rad,
        .velocity_rad_s = encoder_sample.velocity_rad_s,
        .direction_source = encoder_sample.direction_source == ENCODER_DIRECTION_MEASURED ?
            MOTOR_DRIVER_DIRECTION_MEASURED : MOTOR_DRIVER_DIRECTION_INFERRED,
    };
    *sample = next;
    return MOTOR_DRIVER_OK;
}

static MotorDriverStatus SetDirectionHint(void *context, MotorDriverDirectionHint hint) {
    if (hint != MOTOR_DRIVER_HINT_FORWARD && hint != MOTOR_DRIVER_HINT_REVERSE) {
        return MOTOR_DRIVER_ERROR_INVALID_ARGUMENT;
    }
    const EncoderDirectionHint mapped = hint == MOTOR_DRIVER_HINT_FORWARD ?
        ENCODER_HINT_FORWARD : ENCODER_HINT_REVERSE;
    return MapStatus(MotorTm4c123_SetDirectionHint(context, mapped));
}

static const MotorDriverOps ops = {
    .set_effort = SetEffort,
    .get_effort = GetEffort,
    .stop = Stop,
    .sample = Sample,
    .set_direction_hint = SetDirectionHint,
};

MotorDriverStatus MotorTm4c123_BindDriver(MotorTm4c123 *self, MotorDriver *driver) {
    if (self == NULL || driver == NULL) {
        return MOTOR_DRIVER_ERROR_INVALID_ARGUMENT;
    }
    float effort;
    const MotorTm4c123Status status = MotorTm4c123_GetEffort(self, &effort);
    if (status != MOTOR_TM4C123_OK) {
        return MapStatus(status);
    }
    return MotorDriver_Bind(driver, &ops, self);
}
