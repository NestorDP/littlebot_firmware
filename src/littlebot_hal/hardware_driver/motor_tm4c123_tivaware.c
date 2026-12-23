/* Copyright (c) 2022-2025 Nestor D. Pereira Neto

 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:

 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.

 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include "littlebot_hal/hardware_driver/motor_tm4c123_tivaware.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "littlebot_hal/hardware_driver/pwm_tm4c123_tivaware.h"

#include "driverlib/gpio.h"
#include "driverlib/sysctl.h"
#include "inc/hw_memmap.h"

#define MOTOR_READY_TIMEOUT 100000U

/* Private types
 * --------------------------------------------------------- */

typedef enum {
    MOTOR_DIRECTION_NONE = 0,
    MOTOR_DIRECTION_FORWARD,
    MOTOR_DIRECTION_REVERSE

} MotorDirection;

typedef struct {
    uint32_t gpio_peripheral;
    uint32_t gpio_base;

    uint8_t direction_pins;
    uint8_t forward_value;
    uint8_t reverse_value;

    PwmTm4c123Channel pwm_channel;

} MotorHardware;

/* Private hardware configuration
 * --------------------------------------------------------- */
static const MotorHardware motor_hardware[MOTOR_SIDE_COUNT] = {
    [MOTOR_SIDE_RIGHT] =
        {.gpio_peripheral = SYSCTL_PERIPH_GPIOE,
         .gpio_base = GPIO_PORTE_BASE,

         .direction_pins = GPIO_PIN_2 | GPIO_PIN_3,
         .forward_value = GPIO_PIN_3,
         .reverse_value = GPIO_PIN_2,

         .pwm_channel = PWM_TM4C123_CHANNEL_3},

    [MOTOR_SIDE_LEFT] =
        {.gpio_peripheral = SYSCTL_PERIPH_GPIOD,
         .gpio_base = GPIO_PORTD_BASE,

         .direction_pins = GPIO_PIN_2 | GPIO_PIN_3,
         .forward_value = GPIO_PIN_3,
         .reverse_value = GPIO_PIN_2,

         .pwm_channel = PWM_TM4C123_CHANNEL_2}
};

/* Private resource ownership
 * --------------------------------------------------------- */
static MotorTm4c123 *motor_owners[MOTOR_SIDE_COUNT] = {NULL, NULL};

/* Private validation functions
 * --------------------------------------------------------- */
static bool IsValidSide(MotorSide side) {
    return (side == MOTOR_SIDE_RIGHT) || (side == MOTOR_SIDE_LEFT);
}

static bool IsValidEffort(float effort) {
    return (effort >= -1.0F) && (effort <= 1.0F);
}

static bool IsOwned(const MotorTm4c123 *self) {
    return IsValidSide(self->side) && (motor_owners[self->side] == self);
}

static bool IsInitialized(const MotorTm4c123 *self) {
    return self->initialized && IsOwned(self);
}

/* Private peripheral functions
 * --------------------------------------------------------- */
static bool WaitPeripheralReady(uint32_t peripheral) {
    uint32_t timeout = MOTOR_READY_TIMEOUT;

    while (timeout > 0U) {
        if (SysCtlPeripheralReady(peripheral)) {
            return true;
        }
        timeout--;
    }

    return false;
}

static void SetDirection(const MotorHardware *hardware, MotorDirection direction) {
    uint8_t value = 0U;

    if (direction == MOTOR_DIRECTION_FORWARD) {
        value = hardware->forward_value;
    } else if (direction == MOTOR_DIRECTION_REVERSE) {
        value = hardware->reverse_value;
    } else {
        value = 0U;
    }

    GPIOPinWrite(hardware->gpio_base, hardware->direction_pins, value);
}

static void ConfigureDirectionGpio(const MotorHardware *hardware) {
    /* Preload the output latch before enabling GPIO output. */
    GPIOPinWrite(hardware->gpio_base, hardware->direction_pins, 0U);

    GPIOPinTypeGPIOOutput(hardware->gpio_base, hardware->direction_pins);

    /* Establish the requested initial direction state. */
    SetDirection(hardware, MOTOR_DIRECTION_NONE);
}

/* Private effort functions
 * --------------------------------------------------------- */
static MotorDirection GetDirection(float effort) {
    MotorDirection direction = MOTOR_DIRECTION_NONE;

    if (effort > 0.0F) {
        direction = MOTOR_DIRECTION_FORWARD;
    } else if (effort < 0.0F) {
        direction = MOTOR_DIRECTION_REVERSE;
    } else {
        direction = MOTOR_DIRECTION_NONE;
    }

    return direction;
}

static float CalculateDutyCycle(float effort) {
    float duty_cycle = effort;

    if (effort < 0.0F) {
        duty_cycle = -effort;
    }

    return duty_cycle;
}

static bool IsReversal(float current_effort, float requested_effort) {
    return ((current_effort > 0.0F) && (requested_effort < 0.0F)) ||
           ((current_effort < 0.0F) && (requested_effort > 0.0F));
}

/* Private lifecycle functions
 * --------------------------------------------------------- */
static void ResetInstance(MotorTm4c123 *self) {
    self->pwm = NULL;
    self->encoder = NULL;
    self->feedback_ready = false;
    self->channel = PWM_TM4C123_CHANNEL_COUNT;
    self->side = MOTOR_SIDE_COUNT;
    self->effort = 0.0F;
    self->initialized = false;
    self->faulted = false;
    self->direction_configured = false;
}

/*
 * Quiesce only the owned channel. Do not write direction pins or update
 * duty unless the PWM dependency has accepted the disable request.
 * A successful return is a command-level result, not a measured pin state.
 */
static MotorTm4c123Status Quiesce(MotorTm4c123 *self) {
    MotorTm4c123Status status = MOTOR_TM4C123_OK;
    const MotorHardware *hardware = &motor_hardware[self->side];

    if (PwmTm4c123_DisableChannel(self->pwm, self->channel) != PWM_TM4C123_OK) {
        return MOTOR_TM4C123_ERROR_PWM;
    }

    if (self->direction_configured) {
        if (SysCtlPeripheralReady(hardware->gpio_peripheral)) {
            SetDirection(hardware, MOTOR_DIRECTION_NONE);
        } else {
            status = MOTOR_TM4C123_ERROR_IO;
        }
    }

    /* Still clear the stored duty when GPIO is unavailable. */
    if (PwmTm4c123_SetDutyCycle(self->pwm, self->channel, 0.0F) != PWM_TM4C123_OK) {
        if (status == MOTOR_TM4C123_OK) {
            status = MOTOR_TM4C123_ERROR_PWM;
        }
    }

    return status;
}

/* Preserve the primary error; recovery must not silently permit a restart. */
static void LatchFault(MotorTm4c123 *self) {
    self->faulted = true;
    self->feedback_ready = false;
    /* One bounded cleanup attempt; any outcome requires external inhibit. */
    (void)Quiesce(self);
}

static MotorTm4c123Status PrepareMotorHardware(MotorTm4c123 *self, const MotorHardware *hardware) {
    if (PwmTm4c123_DisableChannel(self->pwm, self->channel) != PWM_TM4C123_OK) {
        return MOTOR_TM4C123_ERROR_PWM;
    }

    if (PwmTm4c123_SetDutyCycle(self->pwm, self->channel, 0.0F) != PWM_TM4C123_OK) {
        return MOTOR_TM4C123_ERROR_PWM;
    }

    SysCtlPeripheralEnable(hardware->gpio_peripheral);

    if (!WaitPeripheralReady(hardware->gpio_peripheral)) {
        return MOTOR_TM4C123_ERROR_IO;
    }

    ConfigureDirectionGpio(hardware);
    self->direction_configured = true;

    return MOTOR_TM4C123_OK;
}

static MotorTm4c123Status ApplyStop(MotorTm4c123 *self) {
    MotorTm4c123Status status = Quiesce(self);

    if (status == MOTOR_TM4C123_OK) {
        self->effort = 0.0F;
    } else {
        LatchFault(self);
    }

    return status;
}

static MotorTm4c123Status ApplyEffort(MotorTm4c123 *self, float effort) {
    MotorTm4c123Status status = MOTOR_TM4C123_OK;

    const MotorHardware *hardware = &motor_hardware[self->side];

    const MotorDirection current_direction = GetDirection(self->effort);

    const MotorDirection requested_direction = GetDirection(effort);

    const float duty_cycle = CalculateDutyCycle(effort);

    if (!SysCtlPeripheralReady(hardware->gpio_peripheral)) {
        status = MOTOR_TM4C123_ERROR_IO;

    } else {
        /*
         * A direction change is permitted only after disabling
         * the allocated PWM channel.
         */
        if (current_direction != requested_direction) {
            if (PwmTm4c123_DisableChannel(self->pwm, self->channel) != PWM_TM4C123_OK) {

                status = MOTOR_TM4C123_ERROR_PWM;

            } else {
                SetDirection(hardware, requested_direction);
            }
        }

        /*
         * Apply the new duty command only if the preceding
         * operations succeeded.
         */
        if (status == MOTOR_TM4C123_OK) {
            if ((PwmTm4c123_SetDutyCycle(self->pwm, self->channel, duty_cycle) != PWM_TM4C123_OK) ||
                (PwmTm4c123_EnableChannel(self->pwm, self->channel) != PWM_TM4C123_OK)) {
                status = MOTOR_TM4C123_ERROR_PWM;

            } else {
                self->effort = effort;
            }
        }
    }

    if (status != MOTOR_TM4C123_OK) {
        LatchFault(self);
    }

    return status;
}

/* Encoder dependency validation uses its public metadata API. */
static bool EncoderMatches(MotorSide side, const EncoderTm4c123Info *info) {
    return (side == MOTOR_SIDE_RIGHT && info->side == ENCODER_SIDE_RIGHT) ||
           (side == MOTOR_SIDE_LEFT && info->side == ENCODER_SIDE_LEFT);
}

static MotorTm4c123Status ReadEncoderInfo(MotorTm4c123 *self, EncoderTm4c123Info *info) {
    if (EncoderTm4c123_GetInfo(self->encoder, info) != ENCODER_TM4C123_OK ||
        !EncoderMatches(self->side, info)) {
        LatchFault(self);
        return MOTOR_TM4C123_ERROR_ENCODER;
    }
    return MOTOR_TM4C123_OK;
}

static MotorTm4c123Status CheckFeedback(MotorTm4c123 *self, float effort) {
    EncoderTm4c123Info info;
    const MotorTm4c123Status status = ReadEncoderInfo(self, &info);
    if (status != MOTOR_TM4C123_OK) {
        return status;
    }
    if (!self->feedback_ready) {
        return MOTOR_TM4C123_ERROR_NOT_READY;
    }
    if (info.mode == ENCODER_MODE_CLOCK_DIRECTION) {
        const EncoderDirectionHint requested = (effort > 0.0F) ?
            ENCODER_HINT_FORWARD : ENCODER_HINT_REVERSE;
        if (info.hint != requested) {
            return MOTOR_TM4C123_ERROR_DIRECTION_HINT_REQUIRED;
        }
    }
    return MOTOR_TM4C123_OK;
}

static MotorTm4c123Status MapAcquisitionFailure(MotorTm4c123 *self,
                                               EncoderTm4c123Status status) {
    if (status == ENCODER_TM4C123_ERROR_NOT_READY) {
        return MOTOR_TM4C123_ERROR_NOT_READY;
    }
    /* Any other failure is unexpected after valid Motor arguments and metadata. */
    LatchFault(self);
    return status == ENCODER_TM4C123_ERROR_DATA_LOSS ?
        MOTOR_TM4C123_ERROR_DATA_LOSS : MOTOR_TM4C123_ERROR_ENCODER;
}

/* Public interface
 * --------------------------------------------------------- */
MotorTm4c123Status MotorTm4c123_Init(MotorTm4c123 *self, const MotorTm4c123Config *config) {
    MotorTm4c123Status status = MOTOR_TM4C123_OK;

    if ((self == NULL) || (config == NULL) || (config->pwm == NULL) || (config->encoder == NULL) ||
        (!IsValidSide(config->side))) {
        status = MOTOR_TM4C123_ERROR_INVALID_ARGUMENT;

    } else if (self->faulted && IsOwned(self)) {
        status = MOTOR_TM4C123_ERROR_FAULTED;

    } else if (self->initialized) {
        status = MOTOR_TM4C123_ERROR_ALREADY_INITIALIZED;

    } else if (motor_owners[config->side] != NULL) {
        status = MOTOR_TM4C123_ERROR_BUSY;

    } else {
        EncoderTm4c123Info info;
        if (EncoderTm4c123_GetInfo(config->encoder, &info) != ENCODER_TM4C123_OK) {
            return MOTOR_TM4C123_ERROR_ENCODER;
        }
        if (!EncoderMatches(config->side, &info)) {
            return MOTOR_TM4C123_ERROR_INVALID_ARGUMENT;
        }
        const MotorHardware *hardware = &motor_hardware[config->side];
        float previous_duty = 0.0F;

        /* Validate the borrowed root without claiming or touching hardware. */
        if (PwmTm4c123_GetDutyCycle(config->pwm, hardware->pwm_channel, &previous_duty) !=
            PWM_TM4C123_OK) {
            status = MOTOR_TM4C123_ERROR_PWM;
        } else {
            /* Reserve the side before the first hardware mutation. */
            self->pwm = config->pwm;
            self->encoder = config->encoder;
            self->feedback_ready = false;
            self->channel = hardware->pwm_channel;
            self->side = config->side;
            self->effort = 0.0F;
            self->initialized = false;
            self->faulted = false;
            self->direction_configured = false;
            motor_owners[self->side] = self;

            status = PrepareMotorHardware(self, hardware);

            if (status == MOTOR_TM4C123_OK) {
                self->initialized = true;
            } else {
                LatchFault(self);
            }
        }
    }

    return status;
}

MotorTm4c123Status MotorTm4c123_SetEffort(MotorTm4c123 *self, float effort) {
    MotorTm4c123Status status = MOTOR_TM4C123_OK;

    if ((self == NULL) || (!IsValidEffort(effort))) {
        status = MOTOR_TM4C123_ERROR_INVALID_ARGUMENT;

    } else if (self->faulted && IsOwned(self)) {
        status = MOTOR_TM4C123_ERROR_FAULTED;

    } else if (!IsInitialized(self)) {
        status = MOTOR_TM4C123_ERROR_NOT_INITIALIZED;

    } else if (IsReversal(self->effort, effort)) {
        status = MOTOR_TM4C123_ERROR_REVERSAL_REQUIRED;

    } else if (GetDirection(effort) == MOTOR_DIRECTION_NONE) {
        status = ApplyStop(self);

    } else {
        status = CheckFeedback(self, effort);
        if (status == MOTOR_TM4C123_OK) {
            status = ApplyEffort(self, effort);
        }
    }

    return status;
}

MotorTm4c123Status MotorTm4c123_GetEffort(const MotorTm4c123 *self, float *effort) {
    MotorTm4c123Status status = MOTOR_TM4C123_OK;

    if ((self == NULL) || (effort == NULL)) {
        status = MOTOR_TM4C123_ERROR_INVALID_ARGUMENT;

    } else if (self->faulted && IsOwned(self)) {
        status = MOTOR_TM4C123_ERROR_FAULTED;

    } else if (!IsInitialized(self)) {
        status = MOTOR_TM4C123_ERROR_NOT_INITIALIZED;

    } else {
        *effort = self->effort;
    }

    return status;
}

MotorTm4c123Status MotorTm4c123_Stop(MotorTm4c123 *self) {
    MotorTm4c123Status status = MOTOR_TM4C123_OK;

    if (self == NULL) {
        status = MOTOR_TM4C123_ERROR_INVALID_ARGUMENT;

    } else if (self->faulted && IsOwned(self)) {
        status = MOTOR_TM4C123_ERROR_FAULTED;

    } else if (!IsInitialized(self)) {
        status = MOTOR_TM4C123_ERROR_NOT_INITIALIZED;

    } else {
        status = ApplyStop(self);
    }

    return status;
}

MotorTm4c123Status MotorTm4c123_Deinit(MotorTm4c123 *self) {
    MotorTm4c123Status status = MOTOR_TM4C123_OK;

    if (self == NULL) {
        status = MOTOR_TM4C123_ERROR_INVALID_ARGUMENT;

    } else if (!IsOwned(self) || (!self->initialized && !self->faulted)) {
        status = MOTOR_TM4C123_ERROR_NOT_INITIALIZED;

    } else {
        /* Recovery is permitted only with users quiesced and external inhibit. */
        status = Quiesce(self);

        if (status == MOTOR_TM4C123_OK) {
            motor_owners[self->side] = NULL;
            ResetInstance(self);
        } else {
            self->faulted = true;
        }
    }

    return status;
}

MotorTm4c123Status MotorTm4c123_Sample(MotorTm4c123 *self, uint64_t now_us,
                                     EncoderTm4c123Sample *sample) {
    if ((self == NULL) || (sample == NULL)) {
        return MOTOR_TM4C123_ERROR_INVALID_ARGUMENT;
    }
    if (self->faulted && IsOwned(self)) {
        return MOTOR_TM4C123_ERROR_FAULTED;
    }
    if (!IsInitialized(self)) {
        return MOTOR_TM4C123_ERROR_NOT_INITIALIZED;
    }
    EncoderTm4c123Info info;
    const MotorTm4c123Status valid = ReadEncoderInfo(self, &info);
    if (valid != MOTOR_TM4C123_OK) {
        return valid;
    }
    EncoderTm4c123Sample next;
    const EncoderTm4c123Status status = EncoderTm4c123_Sample(self->encoder, now_us, &next);
    if (status != ENCODER_TM4C123_OK) {
        return MapAcquisitionFailure(self, status);
    }
    self->feedback_ready = true;
    *sample = next;
    return MOTOR_TM4C123_OK;
}

MotorTm4c123Status MotorTm4c123_SetDirectionHint(MotorTm4c123 *self,
                                               EncoderDirectionHint hint) {
    if ((self == NULL) || (hint != ENCODER_HINT_FORWARD && hint != ENCODER_HINT_REVERSE)) {
        return MOTOR_TM4C123_ERROR_INVALID_ARGUMENT;
    }
    if (self->faulted && IsOwned(self)) {
        return MOTOR_TM4C123_ERROR_FAULTED;
    }
    if (!IsInitialized(self)) {
        return MOTOR_TM4C123_ERROR_NOT_INITIALIZED;
    }
    EncoderTm4c123Info info;
    const MotorTm4c123Status valid = ReadEncoderInfo(self, &info);
    if (valid != MOTOR_TM4C123_OK) {
        return valid;
    }
    if (info.mode == ENCODER_MODE_QUADRATURE) {
        return MOTOR_TM4C123_ERROR_UNSUPPORTED;
    }
    if (hint == info.hint) {
        return MOTOR_TM4C123_OK;
    }
    if (GetDirection(self->effort) != MOTOR_DIRECTION_NONE) {
        return MOTOR_TM4C123_ERROR_REVERSAL_REQUIRED;
    }
    const EncoderTm4c123Status status = EncoderTm4c123_SetDirectionHint(self->encoder, hint);
    if (status != ENCODER_TM4C123_OK) {
        LatchFault(self);
        return MOTOR_TM4C123_ERROR_ENCODER;
    }
    self->feedback_ready = false;
    return MOTOR_TM4C123_OK;
}
