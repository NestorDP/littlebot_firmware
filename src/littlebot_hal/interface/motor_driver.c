#include "littlebot_hal/interface/motor_driver.h"

#include <stdbool.h>
#include <stddef.h>

static bool ValidOps(const MotorDriverOps *ops) {
    return ops != NULL && ops->set_effort != NULL && ops->get_effort != NULL &&
           ops->stop != NULL && ops->sample != NULL && ops->set_direction_hint != NULL;
}

static MotorDriverStatus CheckBinding(const MotorDriver *self) {
    if (self == NULL) {
        return MOTOR_DRIVER_ERROR_INVALID_ARGUMENT;
    }
    if (self->ops == NULL && self->context == NULL) {
        return MOTOR_DRIVER_ERROR_NOT_INITIALIZED;
    }
    if (!ValidOps(self->ops) || self->context == NULL) {
        return MOTOR_DRIVER_ERROR_INVALID_ARGUMENT;
    }
    return MOTOR_DRIVER_OK;
}

MotorDriverStatus MotorDriver_Bind(MotorDriver *self, const MotorDriverOps *ops, void *context) {
    if (self == NULL || !ValidOps(ops) || context == NULL) {
        return MOTOR_DRIVER_ERROR_INVALID_ARGUMENT;
    }
    const MotorDriverStatus state = CheckBinding(self);
    if (state == MOTOR_DRIVER_OK) {
        return MOTOR_DRIVER_ERROR_ALREADY_INITIALIZED;
    }
    if (state != MOTOR_DRIVER_ERROR_NOT_INITIALIZED) {
        return state;
    }
    self->ops = ops;
    self->context = context;
    return MOTOR_DRIVER_OK;
}

MotorDriverStatus MotorDriver_Unbind(MotorDriver *self) {
    const MotorDriverStatus state = CheckBinding(self);
    if (state == MOTOR_DRIVER_OK) {
        self->ops = NULL;
        self->context = NULL;
    }
    return state;
}

MotorDriverStatus MotorDriver_SetEffort(MotorDriver *self, float effort) {
    if (!(effort >= -1.0F && effort <= 1.0F)) {
        return MOTOR_DRIVER_ERROR_INVALID_ARGUMENT;
    }
    const MotorDriverStatus state = CheckBinding(self);
    return state == MOTOR_DRIVER_OK ? self->ops->set_effort(self->context, effort) : state;
}

MotorDriverStatus MotorDriver_GetEffort(const MotorDriver *self, float *effort) {
    if (effort == NULL) {
        return MOTOR_DRIVER_ERROR_INVALID_ARGUMENT;
    }
    const MotorDriverStatus state = CheckBinding(self);
    if (state != MOTOR_DRIVER_OK) {
        return state;
    }
    float next = 0.0F;
    const MotorDriverStatus status = self->ops->get_effort(self->context, &next);
    if (status == MOTOR_DRIVER_OK) {
        *effort = next;
    }
    return status;
}

MotorDriverStatus MotorDriver_Stop(MotorDriver *self) {
    const MotorDriverStatus state = CheckBinding(self);
    return state == MOTOR_DRIVER_OK ? self->ops->stop(self->context) : state;
}

MotorDriverStatus MotorDriver_Sample(MotorDriver *self, uint64_t now_us, MotorDriverSample *sample) {
    if (sample == NULL) {
        return MOTOR_DRIVER_ERROR_INVALID_ARGUMENT;
    }
    const MotorDriverStatus state = CheckBinding(self);
    if (state != MOTOR_DRIVER_OK) {
        return state;
    }
    MotorDriverSample next = {0};
    const MotorDriverStatus status = self->ops->sample(self->context, now_us, &next);
    if (status == MOTOR_DRIVER_OK) {
        *sample = next;
    }
    return status;
}

MotorDriverStatus MotorDriver_SetDirectionHint(MotorDriver *self, MotorDriverDirectionHint hint) {
    if (hint != MOTOR_DRIVER_HINT_FORWARD && hint != MOTOR_DRIVER_HINT_REVERSE) {
        return MOTOR_DRIVER_ERROR_INVALID_ARGUMENT;
    }
    const MotorDriverStatus state = CheckBinding(self);
    return state == MOTOR_DRIVER_OK ? self->ops->set_direction_hint(self->context, hint) : state;
}
