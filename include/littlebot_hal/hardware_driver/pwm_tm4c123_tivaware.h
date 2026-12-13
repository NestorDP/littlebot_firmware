#ifndef LITTLEBOT_HAL_HARDWARE_DRIVER_PWM_TM4C123_TIVAWARE_H
#define LITTLEBOT_HAL_HARDWARE_DRIVER_PWM_TM4C123_TIVAWARE_H

#include <stdbool.h>
#include <stdint.h>

/**
 * @file pwm_tm4c123_tivaware.h
 * @brief Stateful PWM driver for the TM4C123GH6PM.
 *
 * @details
 * Provides independent control of PWM outputs 2 and 3, which share PWM module 0 and generator 1.
 * The driver follows Pattern A of the Littlebot C abstraction standard.
 *
 * @note Only one instance may own the hardware resources at a time.
 * @note The system composition root owns the shared driver instance and is responsible for its
 * lifecycle.
 * @note Motor drivers borrow the shared instance and shall operate only on their allocated
 * channels.
 *
 * @warning The driver is not thread-safe. The caller shall serialize all accesses, including
 * read-only operations and operations on different channels.
 * @warning The driver API shall not be called from an interrupt service routine (ISR).
 * @warning External modules shall not reconfigure the owned generator, outputs or pin multiplexing
 * during the initialized lifecycle.
 */

/**
 * @brief Status codes returned by PWM driver operations.
 */
typedef enum {
    PWM_TM4C123_OK = 0,
    PWM_TM4C123_ERROR_INVALID_ARGUMENT,
    PWM_TM4C123_ERROR_NOT_INITIALIZED,
    PWM_TM4C123_ERROR_ALREADY_INITIALIZED,
    PWM_TM4C123_ERROR_IO,
    PWM_TM4C123_ERROR_BUSY

} PwmTm4c123Status;

/**
 * @brief Logical PWM channel identifiers.
 *
 * @note These values are logical indices and shall not be used directly as TivaWare output
 * identifiers or output masks.
 */
typedef enum {
    PWM_TM4C123_CHANNEL_2 = 0, /**< PWM_OUT_2, PB4. */
    PWM_TM4C123_CHANNEL_3,     /**< PWM_OUT_3, PB5. */
    PWM_TM4C123_CHANNEL_COUNT  /**< Number of channels. */

} PwmTm4c123Channel;

/**
 * @brief Configuration of the shared PWM generator.
 *
 * @details
 * The configuration is copied into the driver instance during initialization and remains
 * unchanged throughout the initialized lifecycle.
 */
typedef struct {
     /**
     * @brief PWM period expressed in PWM clock ticks.
     *
     * @details
     * The period shall be an even integer between 4 and 131070 ticks, inclusive.
     */
    uint32_t period_ticks;
} PwmTm4c123Config;

/**
 * @brief Stateful PWM driver instance.
 *
 * @details
 * Contains the shared generator configuration and the independent operational state of each
 * PWM channel.
 *
 * @note The caller owns the instance storage.
 * @note The instance shall be zero-initialized before its first initialization.
 *
 * @warning The instance address and storage lifetime shall remain valid until successful
 * deinitialization.
 * @warning Members are implementation details and shall not be modified directly by application
 * code.
 * @warning An initialized instance shall not be copied, moved or externally reset.
 */
typedef struct {
    /** Shared PWM generator configuration. */
    PwmTm4c123Config config;

    /** Last accepted normalized duty command per channel. */
    float duty_cycle[PWM_TM4C123_CHANNEL_COUNT];

    /** Logical activation state of each channel. */
    bool channel_enabled[PWM_TM4C123_CHANNEL_COUNT];

    /** Driver initialization state. */
    bool initialized;
} PwmTm4c123;

/**
 * @brief Initialize the shared PWM driver.
 *
 * @details
 * Acquires ownership of PWM0/GEN1 and configures the shared generator and its associated
 * output channels.
 * Both channels remain disabled with zero stored duty commands after successful
 * initialization.
 *
 * @param[in,out] self Pointer to the driver instance.
 * @param[in] config Pointer to the generator configuration.
 *
 * @retval PWM_TM4C123_OK Initialization completed.
 * @retval PWM_TM4C123_ERROR_INVALID_ARGUMENT Invalid instance, configuration pointer or period.
 * @retval PWM_TM4C123_ERROR_ALREADY_INITIALIZED Instance is already initialized.
 * @retval PWM_TM4C123_ERROR_BUSY Hardware resources are owned by another instance.
 * @retval PWM_TM4C123_ERROR_IO Hardware initialization failed.
 *
 * @pre Instance storage has been zero-initialized before its first use.
 * @pre The caller has exclusive access to the hardware and resource ownership state.
 *
 * @post On success, the instance is initialized and both output channels are disabled.
 *
 * @see PWM-INIT-001 through PWM-INIT-005.
 * @see PWM-OWN-001 through PWM-OWN-005.
 * 
 * @pre Configuration storage is readable during initialization and does not overlap the instance.
 * @pre The operation is performed by the system composition root.
 * @pre Global PWM clock configuration and shared peripheral ownership have been coordinated.
 * @pre External modules do not access or reconfigure the owned hardware resources.
 * @note The configuration is copied into the instance. The configuration pointer is not retained.
 */
PwmTm4c123Status PwmTm4c123_Init(PwmTm4c123 *self, const PwmTm4c123Config *config);

/**
 * @brief Configure the duty cycle of a PWM channel.
 *
 * @details
 * Stores a normalized duty command in the inclusive interval [0.0, 1.0].
 * If the channel is enabled, the command is applied to the corresponding physical output.
 * Otherwise, the output remains inactive.
 * The other channel shall remain unaffected.
 *
 * @param[in,out] self Pointer to the driver instance.
 * @param[in] channel Logical PWM channel identifier.
 * @param[in] duty_cycle Normalized duty cycle command.
 *
 * @retval PWM_TM4C123_OK Duty command accepted.
 * @retval PWM_TM4C123_ERROR_INVALID_ARGUMENT Invalid instance, channel or duty command.
 * @retval PWM_TM4C123_ERROR_NOT_INITIALIZED Driver is not initialized.
 *
 * @pre The driver has been successfully initialized.
 *
 * @post On success, the requested duty command is stored.
 *
 * @note NaN, infinity and out-of-range values are rejected.
 *
 * @see PWM-DUTY-001 through PWM-DUTY-008.
 */
PwmTm4c123Status
PwmTm4c123_SetDutyCycle(PwmTm4c123 *self, PwmTm4c123Channel channel, float duty_cycle);

/**
 * @brief Retrieve the configured duty cycle of a channel.
 *
 * @details
 * Returns the last successfully accepted normalized duty command, regardless of the channel
 * enable state.
 *
 * @param[in] self Pointer to the driver instance.
 * @param[in] channel Logical PWM channel identifier.
 * @param[out] duty_cycle Pointer to the output variable.
 *
 * @retval PWM_TM4C123_OK Duty command retrieved.
 * @retval PWM_TM4C123_ERROR_INVALID_ARGUMENT Invalid instance, channel or output pointer.
 * @retval PWM_TM4C123_ERROR_NOT_INITIALIZED Driver is not initialized.
 *
 * @pre The output storage is writable and does not overlap the driver instance.
 * @pre The caller has serialized access to the shared driver instance.
 * @pre The caller is authorized to operate on the selected channel.
 * @pre The hardware is accessible and correctly configured.
 * 
 * @post The output variable is modified only on success.
 *
 * @note This operation returns the stored command, not a measurement of the physical PWM waveform.
 *
 * @see PWM-DUTY-005.
 * @see PWM-VAL-006.
 */
PwmTm4c123Status
PwmTm4c123_GetDutyCycle(const PwmTm4c123 *self, PwmTm4c123Channel channel, float *duty_cycle);

/**
 * @brief Logically enable a PWM channel.
 *
 * @details
 * Activates the selected channel according to its previously configured duty command.
 * A zero-duty channel remains physically inactive. The other channel shall remain unaffected.
 *
 * @param[in,out] self Pointer to the driver instance.
 * @param[in] channel Logical PWM channel identifier.
 *
 * @retval PWM_TM4C123_OK Channel enabled or already enabled.
 * @retval PWM_TM4C123_ERROR_INVALID_ARGUMENT Invalid instance or channel.
 * @retval PWM_TM4C123_ERROR_NOT_INITIALIZED Driver is not initialized.
 *
 * @pre The caller has serialized access to the shared driver instance.
 * @pre The caller is authorized to operate on the selected channel.
 * @pre The hardware is accessible and correctly configured.
 * 
 * @post On success, the selected channel is logically enabled.
 *
 * @note This operation is idempotent.
 *
 * @see PWM-CH-001 through PWM-CH-005.
 */
PwmTm4c123Status PwmTm4c123_EnableChannel(PwmTm4c123 *self, PwmTm4c123Channel channel);

/**
 * @brief Disable an individual PWM channel.
 *
 * @details
 * Makes the selected physical output inactive while preserving its stored duty command.
 * The shared generator and the other channel shall remain operational.
 *
 * @param[in,out] self Pointer to the driver instance.
 * @param[in] channel Logical PWM channel identifier.
 *
 * @retval PWM_TM4C123_OK Channel disabled or already disabled.
 * @retval PWM_TM4C123_ERROR_INVALID_ARGUMENT Invalid instance or channel.
 * @retval PWM_TM4C123_ERROR_NOT_INITIALIZED Driver is not initialized.
 *
 * @pre The caller has serialized access to the shared driver instance.
 * @pre The caller is authorized to operate on the selected channel.
 * @pre The hardware is accessible and correctly configured.
 * 
 * @post On success, the selected channel is disabled and its stored duty command is preserved.
 *
 * @note This operation is idempotent.
 *
 * @see PWM-CH-001 through PWM-CH-005.
 */
PwmTm4c123Status PwmTm4c123_DisableChannel(PwmTm4c123 *self, PwmTm4c123Channel channel);

/**
 * @brief Deinitialize the shared PWM driver.
 *
 * @details
 * Disables both output channels before stopping the shared PWM generator and releasing resource 
 * ownership. Unrelated PWM outputs, peripheral clocks and GPIO pins shall remain unaffected.
 *
 * @param[in,out] self Pointer to the driver instance.
 *
 * @retval PWM_TM4C123_OK Deinitialization completed.
 * @retval PWM_TM4C123_ERROR_INVALID_ARGUMENT Invalid instance pointer.
 * @retval PWM_TM4C123_ERROR_NOT_INITIALIZED Driver is not initialized.
 * @retval PWM_TM4C123_ERROR_IO Safe hardware shutdown could not be established.
 *
 * @pre All users of the shared driver have been quiesced.
 * @pre The caller has exclusive access to the driver.
 * @pre The operation is performed by the system composition root.
 * @pre The caller has exclusive access to the shared hardware and resource ownership state.
 *
 * @post On success, both channels are inactive, stored duty commands are cleared, the generator
 * is stopped and resource ownership is released.
 *
 * @warning This operation shall not be used to stop an individual motor.
 * @warning If safe shutdown cannot be established, ownership is retained and the system shall
 * inhibit motor actuation until fault recovery is completed.
 *
 * @see PWM-DEINIT-001 through PWM-DEINIT-004.
 */
PwmTm4c123Status PwmTm4c123_Deinit(PwmTm4c123 *self);

#endif /* LITTLEBOT_HAL_HARDWARE_DRIVER_PWM_TM4C123_TIVAWARE_H */
