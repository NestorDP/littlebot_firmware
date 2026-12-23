#ifndef LITTLEBOT_HAL_INTERFACE_MOTOR_DRIVER_H
#define LITTLEBOT_HAL_INTERFACE_MOTOR_DRIVER_H

#include <stdint.h>

/**
 * @file motor_driver.h
 * @brief Hardware-independent signed motor command and feedback interface.
 * @details Pattern B: an immutable operations table and a borrowed context.
 * Hardware construction, lifecycle, clock, scheduling and inhibit stay
 * with the composition root. All operations must be serialized externally.
 * The interface owns neither hardware nor context. No hardware headers.
 */
typedef enum {
    MOTOR_DRIVER_OK = 0,
    MOTOR_DRIVER_ERROR_INVALID_ARGUMENT,
    MOTOR_DRIVER_ERROR_NOT_INITIALIZED,
    MOTOR_DRIVER_ERROR_ALREADY_INITIALIZED,
    MOTOR_DRIVER_ERROR_BUSY,
    MOTOR_DRIVER_ERROR_IO,
    MOTOR_DRIVER_ERROR_ACTUATION,
    MOTOR_DRIVER_ERROR_REVERSAL_REQUIRED,
    MOTOR_DRIVER_ERROR_FAULTED,
    MOTOR_DRIVER_ERROR_FEEDBACK,
    MOTOR_DRIVER_ERROR_NOT_READY,
    MOTOR_DRIVER_ERROR_DATA_LOSS,
    MOTOR_DRIVER_ERROR_UNSUPPORTED,
    MOTOR_DRIVER_ERROR_DIRECTION_HINT_REQUIRED
} MotorDriverStatus;

typedef enum {
    MOTOR_DRIVER_HINT_FORWARD = 0,
    MOTOR_DRIVER_HINT_REVERSE
} MotorDriverDirectionHint;

typedef enum {
    MOTOR_DRIVER_DIRECTION_INFERRED = 0,
    MOTOR_DRIVER_DIRECTION_MEASURED
} MotorDriverDirectionSource;

/** Relative, signed wheel feedback; one coherent sample at timestamp_us. */
typedef struct {
    int64_t position_counts;
    int32_t delta_counts;
    uint64_t timestamp_us;
    uint32_t elapsed_us;
    float position_rad;
    float velocity_rad_s;
    MotorDriverDirectionSource direction_source;
} MotorDriverSample;

typedef struct {
    MotorDriverStatus (*set_effort)(void *context, float effort);
    MotorDriverStatus (*get_effort)(const void *context, float *effort);
    MotorDriverStatus (*stop)(void *context);
    MotorDriverStatus (*sample)(void *context, uint64_t now_us, MotorDriverSample *sample);
    MotorDriverStatus (*set_direction_hint)(void *context, MotorDriverDirectionHint hint);
} MotorDriverOps;

/** Caller-owned, zero-initialized view; fields private to the interface. */
typedef struct {
    const MotorDriverOps *ops;
    void *context;
} MotorDriver;

/**
 * @brief Bind an already initialized backend to a zero-initialized view.
 * @pre Context/table lifetimes exceed the binding. Root serializes users.
 * @pre Instance was zero-initialized; table and context do not overlap it.
 * @note No backend lifecycle call is performed. Backend-specific binder
 * should validate operational state; all five callbacks are mandatory.
 */
MotorDriverStatus MotorDriver_Bind(MotorDriver *self, const MotorDriverOps *ops, void *context);

/** @brief Release only the view. Root quiesces users and handles stop/deinit. */
MotorDriverStatus MotorDriver_Unbind(MotorDriver *self);

/**
 * @brief Apply finite normalized signed effort in [-1, 1].
 * @note Zero commands coast, not confirmation of physical standstill.
 * For nonzero effort the root enforces current feedback age and inhibit policy.
 */
MotorDriverStatus MotorDriver_SetEffort(MotorDriver *self, float effort);

/** @brief Read the last accepted command, not measured velocity or torque.
 * @pre Output is writable and does not overlap the view or backend.
 * @note Output unchanged unless OK.
 */
MotorDriverStatus MotorDriver_GetEffort(const MotorDriver *self, float *effort);

/** @brief Command coast; does not guarantee physical standstill. */
MotorDriverStatus MotorDriver_Stop(MotorDriver *self);

/**
 * @brief Acquire feedback using a monotonic timestamp in microseconds.
 * @pre Output is writable and does not overlap the view or backend.
 * @note Output unchanged unless OK. NOT_READY is not zero velocity.
 * Origin, units and freshness follow the concrete backend contract.
 */
MotorDriverStatus MotorDriver_Sample(MotorDriver *self, uint64_t now_us, MotorDriverSample *sample);

/**
 * @brief Request inferred sign for a backend that supports it.
 * @pre Root-confirmed quiet inputs, old interval sampled and approved
 * reversal policy before changing hint. A backend without this capability returns UNSUPPORTED.
 */
MotorDriverStatus MotorDriver_SetDirectionHint(MotorDriver *self, MotorDriverDirectionHint hint);

#endif /* LITTLEBOT_HAL_INTERFACE_MOTOR_DRIVER_H */
