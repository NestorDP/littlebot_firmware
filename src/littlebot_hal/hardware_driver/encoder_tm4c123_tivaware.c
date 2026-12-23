#include "littlebot_hal/hardware_driver/encoder_tm4c123_tivaware.h"

#include <stddef.h>
#include <stdint.h>

#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"
#include "driverlib/qei.h"
#include "driverlib/sysctl.h"
#include "inc/hw_gpio.h"
#include "inc/hw_memmap.h"
#include "inc/hw_qei.h"
#include "inc/hw_types.h"

/*
 * Board policy, NOT EncoderMode values: 0 = unapproved, 1 = C, 2 = Q.
 * Enable a profile only after board review; use synthetic values for host tests.
 */
#define ENCODER_PROFILE_DISABLED 0
#define ENCODER_PROFILE_CLOCK_DIRECTION 1
#define ENCODER_PROFILE_QUADRATURE 2

#ifndef ENCODER_TM4C123_RIGHT_PROFILE
#define ENCODER_TM4C123_RIGHT_PROFILE ENCODER_PROFILE_DISABLED
#endif
#ifndef ENCODER_TM4C123_LEFT_PROFILE
#define ENCODER_TM4C123_LEFT_PROFILE ENCODER_PROFILE_DISABLED
#endif

#if (ENCODER_TM4C123_RIGHT_PROFILE < 0) || (ENCODER_TM4C123_RIGHT_PROFILE > 2) ||                  \
    (ENCODER_TM4C123_LEFT_PROFILE < 0) || (ENCODER_TM4C123_LEFT_PROFILE > 2)
#error "Encoder profiles must be 0 (disabled), 1 (clock/direction) or 2 (quadrature)."
#endif

#define ENCODER_READY_POLL_LIMIT UINT32_C(100000)
#define ENCODER_US_PER_SECOND UINT64_C(1000000)
#define ENCODER_HALF_RANGE UINT32_C(2147483648)
#define ENCODER_COUNTER_RANGE INT64_C(4294967296)
#define ENCODER_TWO_PI 6.28318530717958647692
#define ENCODER_QEI_FLAGS (QEI_INTERROR | QEI_INTDIR | QEI_INTTIMER | QEI_INTINDEX)

typedef struct {
    uint32_t qei_peripheral;
    uint32_t qei_base;
    uint32_t phase_peripheral;
    uint32_t phase_base;
    uint32_t phase_a_mux;
    uint32_t phase_b_mux;
    uint8_t phase_mask;
    uint32_t direction_peripheral;
    uint32_t direction_base;
    uint8_t direction_mask;
    bool protected_pd7;
    uint32_t approved_profile;
} EncoderHardware;

/* Proposed legacy allocation; not a claim that either physical profile is approved. */
static const EncoderHardware hardware[ENCODER_SIDE_COUNT] = {
    [ENCODER_SIDE_RIGHT] =
        {
            .qei_peripheral = SYSCTL_PERIPH_QEI1,
            .qei_base = QEI1_BASE,
            .phase_peripheral = SYSCTL_PERIPH_GPIOC,
            .phase_base = GPIO_PORTC_BASE,
            .phase_a_mux = GPIO_PC5_PHA1,
            .phase_b_mux = GPIO_PC6_PHB1,
            .phase_mask = GPIO_PIN_5 | GPIO_PIN_6,
            .direction_peripheral = SYSCTL_PERIPH_GPIOF,
            .direction_base = GPIO_PORTF_BASE,
            .direction_mask = GPIO_PIN_4,
            .protected_pd7 = false,
            .approved_profile = ENCODER_TM4C123_RIGHT_PROFILE,
        },
    [ENCODER_SIDE_LEFT] =
        {
            .qei_peripheral = SYSCTL_PERIPH_QEI0,
            .qei_base = QEI0_BASE,
            .phase_peripheral = SYSCTL_PERIPH_GPIOD,
            .phase_base = GPIO_PORTD_BASE,
            .phase_a_mux = GPIO_PD6_PHA0,
            .phase_b_mux = GPIO_PD7_PHB0,
            .phase_mask = GPIO_PIN_6 | GPIO_PIN_7,
            .direction_peripheral = SYSCTL_PERIPH_GPIOC,
            .direction_base = GPIO_PORTC_BASE,
            .direction_mask = GPIO_PIN_7,
            .protected_pd7 = true,
            .approved_profile = ENCODER_TM4C123_LEFT_PROFILE,
        },
};

static EncoderTm4c123 *owners[ENCODER_SIDE_COUNT];

static bool IsValidSide(EncoderSide side) {
    return (side == ENCODER_SIDE_RIGHT) || (side == ENCODER_SIDE_LEFT);
}

static bool IsValidHint(EncoderDirectionHint hint) {
    return (hint == ENCODER_HINT_FORWARD) || (hint == ENCODER_HINT_REVERSE);
}

static uint64_t CountBound(uint32_t rate, uint32_t interval_us) {
    const uint64_t product = (uint64_t)rate * (uint64_t)interval_us;
    return (product / ENCODER_US_PER_SECOND) +
           ((product % ENCODER_US_PER_SECOND) != 0U ? UINT64_C(1) : UINT64_C(0));
}

static bool IsValidConfig(const EncoderTm4c123Config *config) {
    if (!IsValidSide(config->side) || (config->counts_per_wheel_rev == 0U) ||
        (config->min_sample_interval_us == 0U) || (config->max_sample_interval_us == 0U) ||
        (config->min_sample_interval_us > config->max_sample_interval_us) ||
        (config->max_count_rate_hz == 0U) ||
        (CountBound(config->max_count_rate_hz, config->max_sample_interval_us) >=
         (uint64_t)ENCODER_HALF_RANGE)) {
        return false;
    }

    if (config->mode == ENCODER_MODE_CLOCK_DIRECTION) {
        return IsValidHint(config->initial_hint);
    }
    if (config->mode == ENCODER_MODE_QUADRATURE) {
        return (config->initial_hint == ENCODER_HINT_NONE) && !config->forward_level_high;
    }
    return false;
}

static bool IsSupported(const EncoderTm4c123Config *config) {
    const uint32_t profile = hardware[config->side].approved_profile;
    return ((profile == ENCODER_PROFILE_CLOCK_DIRECTION) &&
            (config->mode == ENCODER_MODE_CLOCK_DIRECTION)) ||
           ((profile == ENCODER_PROFILE_QUADRATURE) && (config->mode == ENCODER_MODE_QUADRATURE));
}

static bool IsOwned(const EncoderTm4c123 *self) {
    return IsValidSide(self->config.side) && (owners[self->config.side] == self);
}

static EncoderTm4c123Status LatchFault(EncoderTm4c123 *self, EncoderTm4c123Status status) {
    self->faulted = true;
    return status;
}

static bool WaitPeripheralReady(uint32_t peripheral) {
    for (uint32_t polls = 0U; polls < ENCODER_READY_POLL_LIMIT; ++polls) {
        if (SysCtlPeripheralReady(peripheral)) {
            return true;
        }
    }
    return false;
}

static bool EnablePeripheral(uint32_t peripheral) {
    SysCtlPeripheralEnable(peripheral);
    return WaitPeripheralReady(peripheral);
}

static bool PrepareClocks(const EncoderHardware *hw, EncoderMode mode) {
    if (!EnablePeripheral(hw->qei_peripheral) || !EnablePeripheral(hw->phase_peripheral)) {
        return false;
    }
    return (mode != ENCODER_MODE_CLOCK_DIRECTION) || EnablePeripheral(hw->direction_peripheral);
}

static bool ResourcesReady(const EncoderHardware *hw, EncoderMode mode) {
    return SysCtlPeripheralReady(hw->qei_peripheral) &&
           SysCtlPeripheralReady(hw->phase_peripheral) &&
           ((mode != ENCODER_MODE_CLOCK_DIRECTION) ||
            SysCtlPeripheralReady(hw->direction_peripheral));
}

static bool QeiEnabled(const EncoderHardware *hw) {
    return (HWREG(hw->qei_base + QEI_O_CTL) & QEI_CTL_ENABLE) != 0U;
}

/*
 * TM4C123 QEI ENABLE is documented as clearable by peripheral reset.
 * The QEI is exclusively owned; never reset a shared GPIO port.
 */
static bool ResetQei(const EncoderHardware *hw) {
    SysCtlPeripheralReset(hw->qei_peripheral);
    return WaitPeripheralReady(hw->qei_peripheral) && !QeiEnabled(hw);
}

static void StopQei(const EncoderHardware *hw) {
    QEIIntDisable(hw->qei_base, ENCODER_QEI_FLAGS);
    QEIVelocityDisable(hw->qei_base);
    QEIDisable(hw->qei_base);
    QEIIntClear(hw->qei_base, ENCODER_QEI_FLAGS);
}

/* Temporarily permit PD7 configuration and restore its original commit/lock policy. */
static void ConfigurePhasePins(const EncoderHardware *hw, bool enable) {
    bool was_locked = false;
    bool was_committed = false;

    if (hw->protected_pd7) {
        was_locked = HWREG(hw->phase_base + GPIO_O_LOCK) == GPIO_LOCK_LOCKED;
        was_committed = (HWREG(hw->phase_base + GPIO_O_CR) & GPIO_PIN_7) != 0U;
        if (!was_committed) {
            HWREG(hw->phase_base + GPIO_O_LOCK) = GPIO_LOCK_KEY;
            HWREG(hw->phase_base + GPIO_O_CR) |= GPIO_PIN_7;
        }
    }

    if (enable) {
        GPIOPinConfigure(hw->phase_a_mux);
        GPIOPinConfigure(hw->phase_b_mux);
        GPIOPinTypeQEI(hw->phase_base, hw->phase_mask);
    } else {
        GPIOPinTypeGPIOInput(hw->phase_base, hw->phase_mask);
    }

    if (hw->protected_pd7) {
        if (!was_committed) {
            /* Writing GPIOCR itself re-locks GPIOCR; unlock again to restore. */
            HWREG(hw->phase_base + GPIO_O_LOCK) = GPIO_LOCK_KEY;
            HWREG(hw->phase_base + GPIO_O_CR) &= ~(uint32_t)GPIO_PIN_7;
        }
        HWREG(hw->phase_base + GPIO_O_LOCK) = was_locked ? 0U : GPIO_LOCK_KEY;
    }
}

static uint8_t DirectionValue(
    const EncoderHardware *hw, const EncoderTm4c123Config *config, EncoderDirectionHint hint
) {
    const bool high = (hint == ENCODER_HINT_FORWARD) == config->forward_level_high;
    return high ? hw->direction_mask : (uint8_t)0;
}

static void PrepareDirectionPin(const EncoderHardware *hw, const EncoderTm4c123Config *config) {
    const uint8_t value = DirectionValue(hw, config, config->initial_hint);
    /* Preload before output mode; verify physical startup transients on target. */
    GPIOPinWrite(hw->direction_base, hw->direction_mask, value);
    GPIOPinTypeGPIOOutput(hw->direction_base, hw->direction_mask);
    GPIOPinWrite(hw->direction_base, hw->direction_mask, value);
}

static void ConfigureQei(const EncoderHardware *hw, EncoderMode mode) {
    uint32_t flags = QEI_CONFIG_NO_RESET | QEI_CONFIG_NO_SWAP;
    if (mode == ENCODER_MODE_CLOCK_DIRECTION) {
        flags |= QEI_CONFIG_CLOCK_DIR | QEI_CONFIG_CAPTURE_A;
    } else {
        flags |= QEI_CONFIG_QUADRATURE | QEI_CONFIG_CAPTURE_A_B;
    }
    QEIConfigure(hw->qei_base, flags, UINT32_MAX);
    QEIPositionSet(hw->qei_base, 0U);
    QEIIntClear(hw->qei_base, ENCODER_QEI_FLAGS);
    QEIEnable(hw->qei_base);
    /* The device specifies setting a desired initial position after enable. */
    QEIPositionSet(hw->qei_base, 0U);
}

static EncoderTm4c123Status ReadRaw(EncoderTm4c123 *self, uint32_t *raw) {
    const EncoderHardware *const hw = &hardware[self->config.side];
    const bool quadrature = self->config.mode == ENCODER_MODE_QUADRATURE;

    if (!ResourcesReady(hw, self->config.mode) || !QeiEnabled(hw)) {
        return LatchFault(self, ENCODER_TM4C123_ERROR_IO);
    }
    if (quadrature && ((QEIIntStatus(hw->qei_base, false) & QEI_INTERROR) != 0U)) {
        return LatchFault(self, ENCODER_TM4C123_ERROR_DATA_LOSS);
    }
    *raw = QEIPositionGet(hw->qei_base);
    if (quadrature && ((QEIIntStatus(hw->qei_base, false) & QEI_INTERROR) != 0U)) {
        return LatchFault(self, ENCODER_TM4C123_ERROR_DATA_LOSS);
    }
    return ENCODER_TM4C123_OK;
}

static bool
DecodeDelta(const EncoderTm4c123 *self, uint32_t raw, uint32_t elapsed, int64_t *delta) {
    const uint32_t modular = raw - self->last_raw_position;
    if (modular == ENCODER_HALF_RANGE) {
        return false;
    }

    int64_t d = (int64_t)modular;
    if (modular > ENCODER_HALF_RANGE) {
        d -= ENCODER_COUNTER_RANGE;
    }
    if (self->config.invert_count) {
        d = -d;
    }

    const uint64_t magnitude = (uint64_t)((d < 0) ? -d : d);
    if (magnitude > CountBound(self->config.max_count_rate_hz, elapsed)) {
        return false;
    }
    *delta = d;
    return true;
}

static bool ExtendPosition(int64_t position, int64_t delta, int64_t *next) {
    if (((delta > 0) && (position > (INT64_MAX - delta))) ||
        ((delta < 0) && (position < (INT64_MIN - delta)))) {
        return false;
    }
    *next = position + delta;
    return true;
}

static EncoderTm4c123Sample BuildSample(
    const EncoderTm4c123 *self, int64_t position, int64_t delta, uint64_t now_us, uint32_t elapsed
) {
    const double counts_per_rev = (double)self->config.counts_per_wheel_rev;
    const double radians_per_count = ENCODER_TWO_PI / counts_per_rev;
    const EncoderTm4c123Sample next = {
        .position_counts = position,
        .delta_counts = (int32_t)delta,
        .timestamp_us = now_us,
        .elapsed_us = elapsed,
        .position_rad = (float)((double)position * radians_per_count),
        .velocity_rad_s =
            (float)(((double)delta * radians_per_count * 1000000.0) / (double)elapsed),
        .direction_source = (self->config.mode == ENCODER_MODE_QUADRATURE)
                                ? ENCODER_DIRECTION_MEASURED
                                : ENCODER_DIRECTION_INFERRED,
    };
    return next;
}

EncoderTm4c123Status EncoderTm4c123_Init(EncoderTm4c123 *self, const EncoderTm4c123Config *config) {
    if ((self == NULL) || (config == NULL) || !IsValidConfig(config)) {
        return ENCODER_TM4C123_ERROR_INVALID_ARGUMENT;
    }
    if (IsOwned(self)) {
        return self->faulted ? ENCODER_TM4C123_ERROR_FAULTED
                             : ENCODER_TM4C123_ERROR_ALREADY_INITIALIZED;
    }
    if (!IsSupported(config)) {
        return ENCODER_TM4C123_ERROR_UNSUPPORTED;
    }
    if (owners[config->side] != NULL) {
        return ENCODER_TM4C123_ERROR_BUSY;
    }

    *self = (EncoderTm4c123){0};
    self->config = *config;
    self->hint = config->initial_hint;
    owners[config->side] = self;
    const EncoderHardware *const hw = &hardware[config->side];

    if (!PrepareClocks(hw, config->mode)) {
        return LatchFault(self, ENCODER_TM4C123_ERROR_IO);
    }

    self->qei_touched = true;
    if (!ResetQei(hw)) {
        return LatchFault(self, ENCODER_TM4C123_ERROR_IO);
    }
    StopQei(hw);

    if (config->mode == ENCODER_MODE_CLOCK_DIRECTION) {
        PrepareDirectionPin(hw, config);
        self->direction_configured = true;
    }
    ConfigurePhasePins(hw, true);
    self->phase_configured = true;
    ConfigureQei(hw, config->mode);
    if (!QeiEnabled(hw)) {
        return LatchFault(self, ENCODER_TM4C123_ERROR_IO);
    }

    self->initialized = true;
    return ENCODER_TM4C123_OK;
}

static EncoderTm4c123Status CheckOperational(const EncoderTm4c123 *self) {
    if (!IsOwned(self)) {
        return ENCODER_TM4C123_ERROR_NOT_INITIALIZED;
    }
    if (self->faulted) {
        return ENCODER_TM4C123_ERROR_FAULTED;
    }
    return self->initialized ? ENCODER_TM4C123_OK : ENCODER_TM4C123_ERROR_NOT_INITIALIZED;
}

EncoderTm4c123Status EncoderTm4c123_GetInfo(const EncoderTm4c123 *self,
                                           EncoderTm4c123Info *info) {
    if ((self == NULL) || (info == NULL)) {
        return ENCODER_TM4C123_ERROR_INVALID_ARGUMENT;
    }
    const EncoderTm4c123Status status = CheckOperational(self);
    if (status == ENCODER_TM4C123_OK) {
        const EncoderTm4c123Info next = {
            .side = self->config.side,
            .mode = self->config.mode,
            .hint = self->hint,
        };
        *info = next;
    }
    return status;
}

EncoderTm4c123Status
EncoderTm4c123_Sample(EncoderTm4c123 *self, uint64_t now_us, EncoderTm4c123Sample *sample) {
    if ((self == NULL) || (sample == NULL)) {
        return ENCODER_TM4C123_ERROR_INVALID_ARGUMENT;
    }
    EncoderTm4c123Status status = CheckOperational(self);
    if (status != ENCODER_TM4C123_OK) {
        return status;
    }

    uint32_t elapsed = 0U;
    if (self->origin_valid) {
        if (now_us < self->last_timestamp_us) {
            return LatchFault(self, ENCODER_TM4C123_ERROR_DATA_LOSS);
        }
        const uint64_t dt = now_us - self->last_timestamp_us;
        if (dt < (uint64_t)self->config.min_sample_interval_us) {
            return ENCODER_TM4C123_ERROR_NOT_READY;
        }
        if (dt > (uint64_t)self->config.max_sample_interval_us) {
            return LatchFault(self, ENCODER_TM4C123_ERROR_DATA_LOSS);
        }
        elapsed = (uint32_t)dt;
    }

    uint32_t raw = 0U;
    status = ReadRaw(self, &raw);
    if (status != ENCODER_TM4C123_OK) {
        return status;
    }
    if (!self->origin_valid) {
        self->last_raw_position = raw;
        self->last_timestamp_us = now_us;
        self->accumulated_counts = 0;
        self->origin_valid = true;
        return ENCODER_TM4C123_ERROR_NOT_READY;
    }

    int64_t delta = 0;
    int64_t position = 0;
    if (!DecodeDelta(self, raw, elapsed, &delta) ||
        !ExtendPosition(self->accumulated_counts, delta, &position)) {
        return LatchFault(self, ENCODER_TM4C123_ERROR_DATA_LOSS);
    }

    const EncoderTm4c123Sample next = BuildSample(self, position, delta, now_us, elapsed);
    self->last_raw_position = raw;
    self->last_timestamp_us = now_us;
    self->accumulated_counts = position;
    *sample = next;
    return ENCODER_TM4C123_OK;
}

EncoderTm4c123Status
EncoderTm4c123_SetDirectionHint(EncoderTm4c123 *self, EncoderDirectionHint hint) {
    if ((self == NULL) || !IsValidHint(hint)) {
        return ENCODER_TM4C123_ERROR_INVALID_ARGUMENT;
    }
    const EncoderTm4c123Status status = CheckOperational(self);
    if (status != ENCODER_TM4C123_OK) {
        return status;
    }
    if (self->config.mode != ENCODER_MODE_CLOCK_DIRECTION) {
        return ENCODER_TM4C123_ERROR_UNSUPPORTED;
    }
    if (hint == self->hint) {
        return ENCODER_TM4C123_OK;
    }

    const EncoderHardware *const hw = &hardware[self->config.side];
    if (!ResourcesReady(hw, self->config.mode) || !QeiEnabled(hw)) {
        return LatchFault(self, ENCODER_TM4C123_ERROR_IO);
    }
    GPIOPinWrite(hw->direction_base, hw->direction_mask, DirectionValue(hw, &self->config, hint));
    self->hint = hint;
    return ENCODER_TM4C123_OK;
}

EncoderTm4c123Status EncoderTm4c123_Deinit(EncoderTm4c123 *self) {
    if (self == NULL) {
        return ENCODER_TM4C123_ERROR_INVALID_ARGUMENT;
    }
    if (!IsOwned(self)) {
        return ENCODER_TM4C123_ERROR_NOT_INITIALIZED;
    }

    const EncoderSide side = self->config.side;
    const EncoderHardware *const hw = &hardware[side];
    if ((self->qei_touched && !SysCtlPeripheralReady(hw->qei_peripheral)) ||
        (self->phase_configured && !SysCtlPeripheralReady(hw->phase_peripheral)) ||
        (self->direction_configured && !SysCtlPeripheralReady(hw->direction_peripheral))) {
        return LatchFault(self, ENCODER_TM4C123_ERROR_IO);
    }

    if (self->qei_touched) {
        StopQei(hw);
        if (!ResetQei(hw)) {
            return LatchFault(self, ENCODER_TM4C123_ERROR_IO);
        }
        self->qei_touched = false;
    }
    if (self->phase_configured) {
        ConfigurePhasePins(hw, false);
        self->phase_configured = false;
    }
    if (self->direction_configured) {
        GPIOPinTypeGPIOInput(hw->direction_base, hw->direction_mask);
        self->direction_configured = false;
    }

    *self = (EncoderTm4c123){0};
    owners[side] = NULL;
    return ENCODER_TM4C123_OK;
}
