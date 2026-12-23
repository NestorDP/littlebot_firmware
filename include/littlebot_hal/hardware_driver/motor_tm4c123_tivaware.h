// Copyright (c) 2022-2023 Nestor D. Pereira Neto

// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:

// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.

// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#ifndef LITTLEBOT_HAL_HARDWARE_DRIVER_MOTOR_TM4C123_TIVAWARE_H
#define LITTLEBOT_HAL_HARDWARE_DRIVER_MOTOR_TM4C123_TIVAWARE_H

#include <stdbool.h>

#include "littlebot_hal/hardware_driver/pwm_tm4c123_tivaware.h"
#include "littlebot_hal/hardware_driver/encoder_tm4c123_tivaware.h"

/**
 * @file motor_tm4c123_tivaware.h
 * @brief Stateful L298N motor driver for the TM4C123GH6PM.
 *
 * @details
 * Controls one L298N bridge through a borrowed PWM channel
 * and two direction GPIO outputs, and acquires feedback from a
 * borrowed initialized Encoder of the same physical side.
 *
 * The driver follows Pattern A of the Littlebot C abstraction
 * standard.
 *
 * @warning The driver is not thread-safe.
 * @warning The caller shall serialize complete Motor operations (including
 * both instances and reads), ownership transitions and all shared PWM access.
 * @warning The driver shall not be called from an ISR.
 */

/**
 * @brief Status codes returned by Motor driver operations.
 */
typedef enum {
    MOTOR_TM4C123_OK = 0,
    MOTOR_TM4C123_ERROR_INVALID_ARGUMENT,
    MOTOR_TM4C123_ERROR_NOT_INITIALIZED,
    MOTOR_TM4C123_ERROR_ALREADY_INITIALIZED,
    MOTOR_TM4C123_ERROR_BUSY,
    MOTOR_TM4C123_ERROR_IO,
    MOTOR_TM4C123_ERROR_PWM,
    MOTOR_TM4C123_ERROR_REVERSAL_REQUIRED,
    MOTOR_TM4C123_ERROR_FAULTED,
    MOTOR_TM4C123_ERROR_ENCODER,
    MOTOR_TM4C123_ERROR_NOT_READY,
    MOTOR_TM4C123_ERROR_DATA_LOSS,
    MOTOR_TM4C123_ERROR_UNSUPPORTED,
    MOTOR_TM4C123_ERROR_DIRECTION_HINT_REQUIRED

} MotorTm4c123Status;

/**
 * @brief Physical motor identifiers.
 */
typedef enum {
    MOTOR_SIDE_RIGHT = 0,
    MOTOR_SIDE_LEFT,
    MOTOR_SIDE_COUNT

} MotorSide;

/**
 * @brief Motor driver initialization configuration.
 */
typedef struct {
    /** Borrowed and previously initialized PWM driver. */
    PwmTm4c123 *pwm;

    /** Physical motor controlled by this instance. */
    MotorSide side;

    /** Mandatory borrowed, initialized Encoder for the same side. */
    EncoderTm4c123 *encoder;

} MotorTm4c123Config;

/**
 * @brief Stateful Motor driver instance.
 *
 * @note Instance storage is owned by the caller.
 * @note The instance shall be zero-initialized before first use.
 *
 * @warning Members are implementation details and shall not
 * be modified directly by application code.
 *
 * @warning An owned instance (including faulted initialization) shall not be copied,
 * moved or externally reset.
 */
typedef struct {
    /** Borrowed shared PWM driver. */
    PwmTm4c123 *pwm;

    /** Allocated PWM channel. */
    PwmTm4c123Channel channel;

    /** Physical motor identifier. */
    MotorSide side;

    /** Last successfully accepted normalized effort. */
    float effort;

    /** Driver initialization state. */
    bool initialized;

    /** Latched dependency failure; normal operations are prohibited. */
    bool faulted;

    /** Direction GPIO configuration completed during initialization. */
    bool direction_configured;

    /** Borrowed; the composition root retains its lifecycle. */
    EncoderTm4c123 *encoder;

    /** At least one successful feedback sample in this authorization epoch. */
    bool feedback_ready;

} MotorTm4c123;

/**
 * @brief Initialize a Motor driver instance.
 *
 * @param[in,out] self Motor driver instance.
 * @param[in] config Motor configuration.
 *
 * @pre The shared PWM driver has been initialized and the allocated
 * channel is inactive. The system prevents physical actuation during startup.
 * @pre Encoder initialized and operational for the configured side.
 * Its address and lifecycle remain stable until Motor Deinit succeeds.
 * While borrowed, acquire samples and change hints only through Motor.
 * @pre Instance storage has been zero-initialized.
 * @pre Configuration storage does not overlap the instance.
 * @pre The caller has exclusive access to the hardware.
 *
 * @post On success, the motor is initialized in coast mode.
 *
 * @note The configuration is copied into the instance.
 * The configuration pointer is not retained.
 *
 * @note The shared PWM driver lifecycle is not modified.
 * @warning If hardware preparation fails after reserving the side, ownership
 * is retained in the faulted state even though Init failed. Inhibit physical
 * actuation; quiesce callers and recover with Deinit before reuse.
 * A failed PWM dependency validation before reservation leaves no owner.
 */
MotorTm4c123Status MotorTm4c123_Init(MotorTm4c123 *self, const MotorTm4c123Config *config);

/**
 * @brief Apply a normalized signed motor effort.
 *
 * @param[in,out] self Motor driver instance.
 * @param[in] effort Finite normalized effort in [-1, 1].
 *
 * @details
 * Positive effort selects forward actuation.
 * Negative effort selects reverse actuation.
 * Zero effort selects coast mode.
 *
 * The requested PWM duty cycle is the absolute effort.
 *
 * @retval MOTOR_TM4C123_ERROR_REVERSAL_REQUIRED
 * A direct transition between opposite nonzero efforts
 * was requested.
 *
 * @pre The driver has been successfully initialized.
 * @pre The caller has serialized shared PWM access.
 * @pre Nonzero effort requires a successful feedback sample after Motor Init
 * or the last changed direction hint. The root independently enforces age,
 * deadlines, physical inhibit and reversal/standstill policy.
 * @pre Any required reversal protection conditions have
 * been established by the system.
 *
 * @post On success, the requested effort is stored.
 *
 * @warning On IO or PWM failure, the driver attempts a bounded disable/cleanup,
 * latches a fault and requires system inhibit and controlled recovery.
 * @warning This operation does not measure motor velocity
 * or motor current.
 */
MotorTm4c123Status MotorTm4c123_SetEffort(MotorTm4c123 *self, float effort);

/**
 * @brief Retrieve the last successfully accepted effort.
 *
 * @param[in] self Motor driver instance.
 * @param[out] effort Output variable.
 *
 * @pre Output storage is writable and does not overlap
 * the instance.
 *
 * @post Output storage is modified only on success.
 *
 * @retval MOTOR_TM4C123_ERROR_FAULTED Fault latched; output unchanged.
 * @note The returned value represents a command,
 * not measured motor torque or velocity.
 */
MotorTm4c123Status MotorTm4c123_GetEffort(const MotorTm4c123 *self, float *effort);

/**
 * @brief Disable motor actuation using coast mode.
 *
 * @param[in,out] self Motor driver instance.
 *
 * @post On success, the allocated PWM channel is disabled,
 * its duty command is cleared, both direction inputs are
 * LOW and the stored effort is zero.
 *
 * @note This operation is idempotent in the normal initialized lifecycle.
 * @retval MOTOR_TM4C123_ERROR_FAULTED Use controlled Deinit for recovery.
 *
 * @note Stop does not change the Encoder hint or reset its position/history.
 * @warning Successful return does not imply that the
 * physical motor has stopped rotating.
 */
MotorTm4c123Status MotorTm4c123_Stop(MotorTm4c123 *self);

/**
 * @brief Deinitialize a Motor driver instance.
 *
 * @param[in,out] self Motor driver instance.
 *
 * @pre All users of the instance have been quiesced.
 * @pre The borrowed PWM and Encoder lifecycles remain under root control.
 * @pre For fault recovery, the system has independently inhibited actuation.
 * @note Deinit is permitted after an owned partial Init failure.
 * @note For faulted initialization before GPIO configuration, Deinit disables
 * the channel and clears its duty without touching unconfigured GPIO.
 *
 * @post On success, the motor is disabled and ownership
 * of its resources is released.
 *
 * @note The shared PWM generator is not stopped. The borrowed Encoder
 * is not deinitialized, including on partial initialization recovery.
 * @note The other Motor instance remains unaffected.
 *
 * @warning On shutdown failure, ownership is retained.
 * The system shall inhibit motor actuation until recovery.
 */
MotorTm4c123Status MotorTm4c123_Deinit(MotorTm4c123 *self);

/**
 * @brief Acquire coherent feedback; no sample is published on error.
 * @pre Timestamp acquired immediately before this serialized call.
 * @note NOT_READY is non-faulting (origin/early). DATA_LOSS and other
 * dependency failures latch Motor fault and attempt bounded quiescence.
 * The root shall independently inhibit and recover after a fatal error.
 */
MotorTm4c123Status MotorTm4c123_Sample(MotorTm4c123 *self, uint64_t now_us,
                                     EncoderTm4c123Sample *sample);

/**
 * @brief Change inferred direction in C mode; Q mode returns UNSUPPORTED.
 * @pre Changed hint requires coast command AND root-confirmed safe quiet
 * phase inputs with old interval sampled. Coast alone is not standstill.
 * @note Changed hint invalidates prior feedback authorization until a new
 * successful sample. No implicit hint changes occur in SetEffort or Stop.
 */
MotorTm4c123Status MotorTm4c123_SetDirectionHint(MotorTm4c123 *self,
                                               EncoderDirectionHint hint);

#endif /* LITTLEBOT_HAL_HARDWARE_DRIVER_MOTOR_TM4C123_TIVAWARE_H */
