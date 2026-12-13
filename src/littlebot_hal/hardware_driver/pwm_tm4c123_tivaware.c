
#include "littlebot_hal/hardware_driver/pwm_tm4c123_tivaware.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "inc/hw_memmap.h"
#include "inc/hw_pwm.h"
#include "inc/hw_types.h"

#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"
#include "driverlib/pwm.h"

/*
 * Private hardware definitions.
 */

#define PWM_BASE_ADDRESS PWM0_BASE
#define PWM_PERIPHERAL SYSCTL_PERIPH_PWM0
#define PWM_GENERATOR PWM_GEN_1
#define PWM_CLOCK_DIVIDER SYSCTL_PWMDIV_1

#define PWM_GPIO_PERIPHERAL SYSCTL_PERIPH_GPIOB
#define PWM_GPIO_BASE GPIO_PORTB_BASE

#define PWM_GPIO_PINS (GPIO_PIN_4 | GPIO_PIN_5)

#define PWM_OUTPUT_MASK (PWM_OUT_2_BIT | PWM_OUT_3_BIT)

#define PWM_MIN_PERIOD_TICKS (4U)
#define PWM_MAX_PERIOD_TICKS (131070U)

#define PWM_READY_TIMEOUT (100000U)

/*
 * Private data types.
 */

typedef struct {
    uint32_t output;
    uint32_t output_mask;
    uint32_t action_register;
    uint32_t action_normal;
    uint32_t action_constant_low;
    uint32_t action_constant_high;
} PwmChannelHardware;

/*
 * Logical-to-physical channel mapping.
 */
static const PwmChannelHardware pwm_channels[PWM_TM4C123_CHANNEL_COUNT] = {

    [PWM_TM4C123_CHANNEL_2] =
        {.output = PWM_OUT_2,
         .output_mask = PWM_OUT_2_BIT,
         .action_register = PWM_O_1_GENA,

         .action_normal = PWM_X_GENA_ACTCMPAU_ONE | PWM_X_GENA_ACTCMPAD_ZERO,

         .action_constant_low = PWM_1_GENA_ACTZERO_ZERO | PWM_1_GENA_ACTLOAD_ZERO,

         .action_constant_high = PWM_1_GENA_ACTZERO_ONE | PWM_1_GENA_ACTLOAD_ONE},

    [PWM_TM4C123_CHANNEL_3] =
        {.output = PWM_OUT_3,
         .output_mask = PWM_OUT_3_BIT,
         .action_register = PWM_O_1_GENB,

         .action_normal = PWM_X_GENB_ACTCMPBU_ONE | PWM_X_GENB_ACTCMPBD_ZERO,

         .action_constant_low = PWM_1_GENB_ACTZERO_ZERO | PWM_1_GENB_ACTLOAD_ZERO,

         .action_constant_high = PWM_1_GENB_ACTZERO_ONE | PWM_1_GENB_ACTLOAD_ONE}
};

/*
 * Private resource ownership state.
 */
static PwmTm4c123 *pwm_owner = NULL;

/*
 * Validation helpers.
 */
static bool IsValidChannel(PwmTm4c123Channel channel) {
    return ((channel == PWM_TM4C123_CHANNEL_2) || (channel == PWM_TM4C123_CHANNEL_3));
}

static bool IsValidPeriod(uint32_t period_ticks) {
    return (
        (period_ticks >= PWM_MIN_PERIOD_TICKS) && (period_ticks <= PWM_MAX_PERIOD_TICKS) &&
        ((period_ticks % 2U) == 0U)
    );
}

static bool IsValidDutyCycle(float duty_cycle) {
    return ((duty_cycle >= 0.0F) && (duty_cycle <= 1.0F));
}

static bool IsInitialized(const PwmTm4c123 *self) {
    return (self->initialized && (pwm_owner == self));
}

static bool WaitPeripheralReady(uint32_t peripheral) {
    uint32_t timeout = PWM_READY_TIMEOUT;

    while ((!SysCtlPeripheralReady(peripheral)) && (timeout > 0U)) {
        timeout--;
    }
    return SysCtlPeripheralReady(peripheral);
}

/**
 * Hardware configuration helpers
 */
/**
 * @brief Configures immediate output enable updates.
 *
 * Configures PWM outputs 2 and 3 to apply changes to their
 * output enable state immediately, preserving the update
 * configuration of unrelated PWM outputs.
 */
static void ConfigureOutputUpdateMode(void) {
    uint32_t reg = HWREG(PWM_BASE_ADDRESS + PWM_O_ENUPD);
    reg &= ~((uint32_t)(PWM_ENUPD_ENUPD2_M | PWM_ENUPD_ENUPD3_M));
    reg |= PWM_ENUPD_ENUPD2_IMM | PWM_ENUPD_ENUPD3_IMM;
    HWREG(PWM_BASE_ADDRESS + PWM_O_ENUPD) = reg;
}

/**
 * @brief Configures the PWM output polarity.
 *
 * Configures both PWM channels for non-inverted operation
 * and establishes a low output level during applicable
 * fault conditions.
 *
 * @note This function does not configure the fault sources
 *       or enable fault suppression.
 */
static void ConfigureOutputPolarity(void) {
    PWMOutputInvert(PWM_BASE_ADDRESS, PWM_OUTPUT_MASK, false);
    PWMOutputFaultLevel(PWM_BASE_ADDRESS, PWM_OUTPUT_MASK, false);
}

/**
 * @brief Configures local PWM generator synchronization.
 *
 * Configures synchronized updates for the generator load,
 * comparator A, comparator B, generator action A and
 * generator action B registers.
 *
 * Other generator control register fields are preserved.
 *
 * @note Local synchronization does not guarantee atomic
 *       updates across multiple register writes.
 */
static void ConfigureGeneratorSynchronization(void) {
    uint32_t reg = HWREG(PWM_BASE_ADDRESS + PWM_O_1_CTL);

    reg &= ~((uint32_t)(PWM_1_CTL_LOADUPD | PWM_1_CTL_CMPAUPD | PWM_1_CTL_CMPBUPD |
                        PWM_1_CTL_GENAUPD_M | PWM_1_CTL_GENBUPD_M));

    reg |= PWM_1_CTL_LOADUPD | PWM_1_CTL_CMPAUPD | PWM_1_CTL_CMPBUPD | PWM_1_CTL_GENAUPD_LS |
           PWM_1_CTL_GENBUPD_LS;

    HWREG(PWM_BASE_ADDRESS + PWM_O_1_CTL) = reg;
}

/** 
 * Runtime operation helpers 
 */

/**
 * @brief Calculates the nearest realizable PWM pulse width.
 *
 * Quantizes the requested duty cycle according to the two-tick pulse-width granularity of the
 * up/down counting mode.
 *
 * @details Double-precision intermediate arithmetic is intentionally used to reduce rounding
 * errors near quantization boundaries and preserve the rounding policy defined by PWM-DUTY-007.
 *
 * The arithmetic representation shall only be optimized after execution-time characterization and
 * verification of numerical equivalence.
 *
 * @param period_ticks The configured PWM period in ticks.
 * @param duty_cycle The normalized duty-cycle command.
 *
 * @return The quantized pulse width in PWM clock ticks.
 *
 * @pre period_ticks is a supported even period.
 * @pre duty_cycle is finite and within [0.0, 1.0].
 *
 * @see PWM-DUTY-007
 */
static uint32_t CalculatePulseWidth(uint32_t period_ticks, float duty_cycle) {
    uint32_t half_period = period_ticks / 2U;
    uint32_t half_width = (uint32_t)(((double)half_period * (double)duty_cycle) + 0.5);
    return half_width * 2U;
}

static void SetChannelAction(PwmTm4c123Channel channel, uint32_t action) {
    const PwmChannelHardware *hardware = &pwm_channels[channel];

    HWREG(PWM_BASE_ADDRESS + hardware->action_register) = action;
}

static void DisablePhysicalChannel(PwmTm4c123Channel channel) {

    const PwmChannelHardware *hardware = &pwm_channels[channel];

    PWMOutputState(PWM_BASE_ADDRESS, hardware->output_mask, false);

    SetChannelAction(channel, hardware->action_constant_low);
}

static void ApplyDutyCycle(const PwmTm4c123 *self, PwmTm4c123Channel channel, float duty_cycle) {

    const PwmChannelHardware *hardware = &pwm_channels[channel];

    uint32_t pulse_width = CalculatePulseWidth(self->config.period_ticks, duty_cycle);

    if (pulse_width == 0U) {
        DisablePhysicalChannel(channel);

    } else if (pulse_width >= self->config.period_ticks) {
        SetChannelAction(channel, hardware->action_constant_high);

        PWMOutputState(PWM_BASE_ADDRESS, hardware->output_mask, true);

    } else {
        PWMPulseWidthSet(PWM_BASE_ADDRESS, hardware->output, pulse_width);

        SetChannelAction(channel, hardware->action_normal);

        PWMOutputState(PWM_BASE_ADDRESS, hardware->output_mask, true);
    }
}

static void ResetInstance(PwmTm4c123 *self) {
    self->config.period_ticks = 0U;

    self->duty_cycle[PWM_TM4C123_CHANNEL_2] = 0.0F;
    self->duty_cycle[PWM_TM4C123_CHANNEL_3] = 0.0F;

    self->channel_enabled[PWM_TM4C123_CHANNEL_2] = false;
    self->channel_enabled[PWM_TM4C123_CHANNEL_3] = false;

    self->initialized = false;
}

/*
 * Public lifecycle operations.
 */

PwmTm4c123Status PwmTm4c123_Init(PwmTm4c123 *self, const PwmTm4c123Config *config) {

    PwmTm4c123Status status = PWM_TM4C123_OK;

    if ((self == NULL) || (config == NULL) || (!IsValidPeriod(config->period_ticks))) {
        status = PWM_TM4C123_ERROR_INVALID_ARGUMENT;

    } else if (self->initialized) {
        status = PWM_TM4C123_ERROR_ALREADY_INITIALIZED;

    } else if (pwm_owner != NULL) {
        status = PWM_TM4C123_ERROR_BUSY;

    } else {
        SysCtlPeripheralEnable(PWM_GPIO_PERIPHERAL);
        SysCtlPeripheralEnable(PWM_PERIPHERAL);

        if ((!WaitPeripheralReady(PWM_GPIO_PERIPHERAL)) || (!WaitPeripheralReady(PWM_PERIPHERAL))) {

            status = PWM_TM4C123_ERROR_IO;

        } else {
            /*
             * Establish immediate output enable updates.
             */
            ConfigureOutputUpdateMode();

            /*
             * Disable the owned outputs and stop
             * the shared generator.
             */
            PWMOutputState(PWM_BASE_ADDRESS, PWM_OUTPUT_MASK, false);

            PWMGenDisable(PWM_BASE_ADDRESS, PWM_GENERATOR);

            /*
             * Establish inactive GPIO output levels.
             */
            GPIOPinWrite(PWM_GPIO_BASE, PWM_GPIO_PINS, 0U);

            GPIOPinTypeGPIOOutput(PWM_GPIO_BASE, PWM_GPIO_PINS);

            GPIOPinWrite(PWM_GPIO_BASE, PWM_GPIO_PINS, 0U);

            /*
             * Configure the shared PWM clock.
             */
            SysCtlPWMClockSet(PWM_CLOCK_DIVIDER);

            /*
             * Use immediate updates during initialization.
             */
            PWMGenConfigure(
                PWM_BASE_ADDRESS, PWM_GENERATOR, PWM_GEN_MODE_UP_DOWN | PWM_GEN_MODE_DBG_STOP
            );

            /*
             * Ensure independent generator outputs.
             */
            PWMDeadBandDisable(PWM_BASE_ADDRESS, PWM_GENERATOR);

            /*
             * Configure and verify the shared period.
             */
            PWMGenPeriodSet(PWM_BASE_ADDRESS, PWM_GENERATOR, config->period_ticks);

            if (PWMGenPeriodGet(PWM_BASE_ADDRESS, PWM_GENERATOR) != config->period_ticks) {

                status = PWM_TM4C123_ERROR_IO;

            } else {
                /*
                 * Configure active-high outputs and
                 * inactive fault output levels.
                 */
                ConfigureOutputPolarity();

                /*
                 * Establish constant-low generator actions.
                 */
                SetChannelAction(
                    PWM_TM4C123_CHANNEL_2, pwm_channels[PWM_TM4C123_CHANNEL_2].action_constant_low
                );

                SetChannelAction(
                    PWM_TM4C123_CHANNEL_3, pwm_channels[PWM_TM4C123_CHANNEL_3].action_constant_low
                );

                /*
                 * Initialize the compare registers with
                 * valid interior pulse widths.
                 *
                 * The physical outputs remain disabled.
                 */
                PWMPulseWidthSet(PWM_BASE_ADDRESS, PWM_OUT_2, 2U);

                PWMPulseWidthSet(PWM_BASE_ADDRESS, PWM_OUT_3, 2U);

                /*
                 * Establish the runtime update policy.
                 */
                ConfigureGeneratorSynchronization();

                /*
                 * Connect GPIO pins to the PWM peripheral.
                 */
                GPIOPinConfigure(GPIO_PB4_M0PWM2);
                GPIOPinConfigure(GPIO_PB5_M0PWM3);

                GPIOPinTypePWM(PWM_GPIO_BASE, PWM_GPIO_PINS);

                /*
                 * Start the shared generator.
                 */
                PWMGenEnable(PWM_BASE_ADDRESS, PWM_GENERATOR);

                /*
                 * Commit software state and ownership.
                 */
                ResetInstance(self);

                self->config = *config;
                self->initialized = true;

                pwm_owner = self;
            }
        }
    }

    return status;
}

PwmTm4c123Status PwmTm4c123_Deinit(PwmTm4c123 *self) {
    PwmTm4c123Status status = PWM_TM4C123_OK;

    if (self == NULL) {
        status = PWM_TM4C123_ERROR_INVALID_ARGUMENT;
    } else if (!IsInitialized(self)) {
        status = PWM_TM4C123_ERROR_NOT_INITIALIZED;
    } else if ((!SysCtlPeripheralReady(PWM_PERIPHERAL)) ||
               (!SysCtlPeripheralReady(PWM_GPIO_PERIPHERAL))) {
        /*
         * Safe shutdown cannot be established.
         * Preserve ownership and require fault recovery.
         */
        status = PWM_TM4C123_ERROR_IO;
    } else {
        /*
         * Disable both outputs before stopping
         * the shared generator.
         */
        DisablePhysicalChannel(PWM_TM4C123_CHANNEL_2);
        DisablePhysicalChannel(PWM_TM4C123_CHANNEL_3);
        PWMGenDisable(PWM_BASE_ADDRESS, PWM_GENERATOR);

        /*
         * Return the owned pins to inactive GPIO outputs.
         */
        GPIOPinWrite(PWM_GPIO_BASE, PWM_GPIO_PINS, 0U);
        GPIOPinTypeGPIOOutput(PWM_GPIO_BASE, PWM_GPIO_PINS);

        /*
         * Clear the software state and release ownership.
         */
        ResetInstance(self);
        pwm_owner = NULL;
    }

    return status;
}

/*
 * Public channel operations.
 */

PwmTm4c123Status
PwmTm4c123_SetDutyCycle(PwmTm4c123 *self, PwmTm4c123Channel channel, float duty_cycle) {
    PwmTm4c123Status status = PWM_TM4C123_OK;

    if ((self == NULL) || (!IsValidChannel(channel)) || (!IsValidDutyCycle(duty_cycle))) {

        status = PWM_TM4C123_ERROR_INVALID_ARGUMENT;

    } else if (!IsInitialized(self)) {

        status = PWM_TM4C123_ERROR_NOT_INITIALIZED;

    } else {

        if (self->channel_enabled[channel]) {
            ApplyDutyCycle(self, channel, duty_cycle);
        }

        self->duty_cycle[channel] = duty_cycle;
    }

    return status;
}

PwmTm4c123Status
PwmTm4c123_GetDutyCycle(const PwmTm4c123 *self, PwmTm4c123Channel channel, float *duty_cycle) {
    PwmTm4c123Status status = PWM_TM4C123_OK;

    if ((self == NULL) || (duty_cycle == NULL) || (!IsValidChannel(channel))) {

        status = PWM_TM4C123_ERROR_INVALID_ARGUMENT;

    } else if (!IsInitialized(self)) {

        status = PWM_TM4C123_ERROR_NOT_INITIALIZED;

    } else {

        *duty_cycle = self->duty_cycle[channel];
    }

    return status;
}

PwmTm4c123Status PwmTm4c123_EnableChannel(PwmTm4c123 *self, PwmTm4c123Channel channel) {
    PwmTm4c123Status status = PWM_TM4C123_OK;

    if ((self == NULL) || (!IsValidChannel(channel))) {

        status = PWM_TM4C123_ERROR_INVALID_ARGUMENT;

    } else if (!IsInitialized(self)) {

        status = PWM_TM4C123_ERROR_NOT_INITIALIZED;

    } else {

        if (!self->channel_enabled[channel]) {

            ApplyDutyCycle(self, channel, self->duty_cycle[channel]);

            self->channel_enabled[channel] = true;
        }
    }

    return status;
}

PwmTm4c123Status PwmTm4c123_DisableChannel(PwmTm4c123 *self, PwmTm4c123Channel channel) {
    PwmTm4c123Status status = PWM_TM4C123_OK;

    if ((self == NULL) || (!IsValidChannel(channel))) {

        status = PWM_TM4C123_ERROR_INVALID_ARGUMENT;

    } else if (!IsInitialized(self)) {

        status = PWM_TM4C123_ERROR_NOT_INITIALIZED;

    } else {

        if (self->channel_enabled[channel]) {

            DisablePhysicalChannel(channel);

            self->channel_enabled[channel] = false;
        }
    }

    return status;
}
