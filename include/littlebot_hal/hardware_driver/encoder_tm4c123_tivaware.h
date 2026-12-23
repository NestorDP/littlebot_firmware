#ifndef LITTLEBOT_HAL_HARDWARE_DRIVER_ENCODER_TM4C123_TIVAWARE_H
#define LITTLEBOT_HAL_HARDWARE_DRIVER_ENCODER_TM4C123_TIVAWARE_H

#include <stdbool.h>
#include <stdint.h>

/**
 * @file encoder_tm4c123_tivaware.h
 * @brief Timestamped, relative wheel position and velocity acquisition.
 *
 * Pattern A: caller-owned storage; direct typed operations.
 * All operations, including operations on different instances and shared
 * GPIO configuration, require external serialization. Not ISR-callable.
 */

typedef struct EncoderTm4c123 EncoderTm4c123;

typedef enum {
    ENCODER_TM4C123_OK = 0,
    ENCODER_TM4C123_ERROR_INVALID_ARGUMENT,
    ENCODER_TM4C123_ERROR_NOT_INITIALIZED,
    ENCODER_TM4C123_ERROR_ALREADY_INITIALIZED,
    ENCODER_TM4C123_ERROR_BUSY,
    ENCODER_TM4C123_ERROR_IO,
    ENCODER_TM4C123_ERROR_NOT_READY,
    ENCODER_TM4C123_ERROR_DATA_LOSS,
    ENCODER_TM4C123_ERROR_UNSUPPORTED,
    ENCODER_TM4C123_ERROR_FAULTED
} EncoderTm4c123Status;

typedef enum { ENCODER_SIDE_RIGHT = 0, ENCODER_SIDE_LEFT, ENCODER_SIDE_COUNT } EncoderSide;

typedef enum { ENCODER_MODE_CLOCK_DIRECTION = 0, ENCODER_MODE_QUADRATURE } EncoderMode;

typedef enum {
    ENCODER_HINT_NONE = 0,
    ENCODER_HINT_FORWARD,
    ENCODER_HINT_REVERSE
} EncoderDirectionHint;

typedef enum { ENCODER_DIRECTION_INFERRED = 0, ENCODER_DIRECTION_MEASURED } EncoderDirectionSource;

/** @brief Immutable configuration copied at initialization. */
typedef struct {
    EncoderSide side;
    EncoderMode mode;
    uint32_t counts_per_wheel_rev;     /**< Effective decoded counts per wheel revolution. */
    uint32_t min_sample_interval_us;   /**< Minimum accepted interval, nonzero. */
    uint32_t max_sample_interval_us;   /**< Maximum accepted interval, nonzero. */
    uint32_t max_count_rate_hz;        /**< Conservative bound on physical count rate. */
    bool invert_count;                 /**< Reverse the raw count sign in software. */
    bool forward_level_high;           /**< C mode direction pin polarity; false in Q. */
    EncoderDirectionHint initial_hint; /**< FORWARD/REVERSE in C; NONE in Q. */
} EncoderTm4c123Config;

/** @brief A coherent relative-position and net-average-velocity sample. */
typedef struct {
    int64_t position_counts;
    int32_t delta_counts;
    uint64_t timestamp_us;
    uint32_t elapsed_us;
    float position_rad;
    float velocity_rad_s;
    EncoderDirectionSource direction_source;
} EncoderTm4c123Sample;

/** @brief Read-only metadata of an operational, caller-owned Encoder. */
typedef struct {
    EncoderSide side;
    EncoderMode mode;
    EncoderDirectionHint hint;
} EncoderTm4c123Info;

/**
 * @brief Caller-allocated instance; initialize with {0} before first use.
 *
 * Members are private to the implementation. Do not modify, copy or move
 * an owned object, including an object whose initialization has failed
 * after claiming its hardware. Its address must remain stable.
 */
struct EncoderTm4c123 {
    EncoderTm4c123Config config;
    bool initialized;
    bool faulted;
    bool qei_touched;
    bool phase_configured;
    bool direction_configured;
    bool origin_valid;
    uint32_t last_raw_position;
    uint64_t last_timestamp_us;
    int64_t accumulated_counts;
    EncoderDirectionHint hint;
};

/**
 * @brief Claim one side and configure its QEI and assigned GPIO pins.
 * @param self Writable zero-initialized or previously deinitialized instance.
 * @param config Valid non-overlapping configuration, copied on claim.
 * @pre External serialization; root inhibits motor actuation and ensures
 *      approved board allocation, sign calibration and quiet phase inputs.
 * @pre Timing bounds are nonzero, min <= max, and ceil(rate * max / 1e6)
 *      is strictly less than 2^31. Effective counts per revolution is nonzero.
 * @return OK, INVALID_ARGUMENT, ALREADY_INITIALIZED, BUSY, UNSUPPORTED,
 *         FAULTED or IO (owned fault; recover using Deinit).
 */
EncoderTm4c123Status EncoderTm4c123_Init(EncoderTm4c123 *self, const EncoderTm4c123Config *config);

/**
 * @brief Query operational metadata without hardware I/O or history changes.
 * @pre External serialization; output does not overlap instance storage.
 * @return OK, INVALID_ARGUMENT, NOT_INITIALIZED or FAULTED.
 * @note Output is unchanged unless OK. This is not a hardware health check.
 */
EncoderTm4c123Status EncoderTm4c123_GetInfo(const EncoderTm4c123 *self,
                                           EncoderTm4c123Info *info);

/**
 * @brief Acquire one timestamped sample from the selected QEI.
 * @param self Instance initialized by Init.
 * @param now_us Monotonic, non-wrapping time captured just before this call.
 * @param sample Writable output, non-overlapping instance storage.
 * @pre External serialization and characterized acquisition-delay bound.
 * @return OK if a new sample was produced; NOT_READY for the initial origin
 *         or an early call; DATA_LOSS or IO latches a fault; also
 *         INVALID_ARGUMENT, NOT_INITIALIZED or FAULTED.
 * @note Output is unchanged unless OK. First NOT_READY establishes the
 *       relative origin; later early calls do not advance history.
 */
EncoderTm4c123Status
EncoderTm4c123_Sample(EncoderTm4c123 *self, uint64_t now_us, EncoderTm4c123Sample *sample);

/**
 * @brief Set an inferred direction hint, only in clock/direction mode.
 * @param self Initialized instance.
 * @param hint FORWARD or REVERSE.
 * @pre External serialization; before a changed hint the root ensures no
 *      phase-A edges and implements the approved reversal policy.
 * @return OK, UNSUPPORTED in quadrature mode, INVALID_ARGUMENT,
 *         NOT_INITIALIZED, FAULTED or IO (latches a fault).
 * @note A hint is neither measured direction nor motor actuation.
 */
EncoderTm4c123Status
EncoderTm4c123_SetDirectionHint(EncoderTm4c123 *self, EncoderDirectionHint hint);

/**
 * @brief Release the claimed QEI and configured pins, including partial Init.
 * @param self Instance previously claimed by Init.
 * @pre Consumers quiesced, motor independently inhibited, operations serialized.
 * @return OK releases ownership; IO retains the claim and fault for recovery;
 *         also INVALID_ARGUMENT or NOT_INITIALIZED.
 * @note Shared peripheral clocks remain enabled. No guarantee of motor stop.
 */
EncoderTm4c123Status EncoderTm4c123_Deinit(EncoderTm4c123 *self);

#endif /* LITTLEBOT_HAL_HARDWARE_DRIVER_ENCODER_TM4C123_TIVAWARE_H */
