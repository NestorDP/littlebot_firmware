.. _motor-interface-contract:

Motor Interface Contract
========================

:Revision: 0.1
:Status: Proposed; source-reviewed, not approved or verified
:Scope: Hardware-independent MotorDriver (HAL interface)
:Requirements: :ref:`motor-interface-requirements`
:Design: :ref:`motor-interface-design`

Purpose
-------

Define the portable signed-effort and wheel-feedback API used by firmware
functionalities. The concrete backend owns initialization, hardware
configuration, resource ownership and hardware error handling. The
composition root owns scheduling, time acquisition, independent protection,
physical reversal policy and dependency lifetime. This interface does not
control hardware directly or implement a control algorithm.

The TM4C123 implementation is described in :ref:`motor-driver-contract`.
The source-reviewed portable API is declared in
``include/littlebot_hal/interface/motor_driver.h``.

Public API
----------

.. code-block:: c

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
       MotorDriverStatus (*sample)(void *context, uint64_t now_us,
                                   MotorDriverSample *sample);
       MotorDriverStatus (*set_direction_hint)(void *context,
                                              MotorDriverDirectionHint hint);
   } MotorDriverOps;

   typedef struct {
       const MotorDriverOps *ops;
       void *context;
   } MotorDriver;

   MotorDriverStatus MotorDriver_Bind(MotorDriver *self,
                                     const MotorDriverOps *ops, void *context);
   MotorDriverStatus MotorDriver_Unbind(MotorDriver *self);
   MotorDriverStatus MotorDriver_SetEffort(MotorDriver *self, float effort);
   MotorDriverStatus MotorDriver_GetEffort(const MotorDriver *self, float *effort);
   MotorDriverStatus MotorDriver_Stop(MotorDriver *self);
   MotorDriverStatus MotorDriver_Sample(MotorDriver *self, uint64_t now_us,
                                        MotorDriverSample *sample);
   MotorDriverStatus MotorDriver_SetDirectionHint(
       MotorDriver *self, MotorDriverDirectionHint hint);

This API uses Pattern B, an immutable operations table and borrowed opaque
context. All five callbacks are mandatory. The control view is not the
hardware object. There is no portable Init/Deinit, Create, physical side
selector or hardware configuration field. The backend-specific binder may
validate operational state before calling Bind. The generic Bind cannot
verify hardware readiness.

Binding lifecycle
-----------------

The caller provides zero-initialized, writable MotorDriver storage. A
valid unbound view has both pointers NULL; a valid bound view has a complete
ops table and non-NULL context. Other combinations are malformed and rejected.
The backend and static immutable table must remain valid throughout the
binding. Storage must not overlap context/table or any output object.
Do not mutate view members directly. The root ensures one legitimate control
path per physical resource, including when multiple views of one context
would otherwise be technically possible.

.. list-table::
   :header-rows: 1

   * - Operation
     - Unbound
     - Bound
     - Malformed
   * - Bind, valid arguments
     - OK, bound
     - ALREADY_INITIALIZED, unchanged
     - INVALID_ARGUMENT, unchanged
   * - Unbind
     - NOT_INITIALIZED
     - OK, unbound
     - INVALID_ARGUMENT
   * - SetEffort, GetEffort, Stop, Sample, SetDirectionHint (valid arguments)
     - NOT_INITIALIZED; no dispatch
     - Dispatch exactly once; binding unchanged
     - INVALID_ARGUMENT; no dispatch

Bind first validates self, entire supplied table and context, then checks
existing view state. Unbind clears ops and context only if validly bound;
performs no callback and does not Stop or Deinit. Hardware state (including
a backend fault) is independent of view binding. Root quiesces all callers
and unbinds before backend deinitialization, ensuring physical inhibit and
controlled recovery as required. Rebind only after successful Unbind.

Command semantics
-----------------

SetEffort accepts finite float values in [-1, 1] inclusive, rejects NaN,
infinities and out-of-range values without dispatch. Positive commands select
configured forward, negative reverse and either signed zero requests coast.
This is a normalized actuation command, not measured torque, speed or
current. GetEffort reports the last successfully accepted logical command;
it is not a measurement. A successful Stop requests coast and clears the
logical command. Stop and zero effort do not establish physical standstill
and are not an emergency protection mechanism.

The backend enforces its operational state, direct command reversal policy,
and applicable feedback prerequisites. A rejected direct opposite-nonzero
transition returns REVERSAL_REQUIRED in the current backend. A tiny
nonzero logical effort is not Stop even if actuation quantizes to zero.
Portable clients shall respect backend-specific requirements without
depending on PWM or GPIO details. Nonzero actuation requires root-authorized
feedback freshness, deadlines, reversal/standstill policy and independent
inhibit; a valid historic sample alone is not sufficient.

Feedback and direction
----------------------

Sample takes a monotonic non-wrapping timestamp in microseconds captured
immediately before the serialized call. The portable layer forwards it
unchanged; the backend defines its valid time domain, origin, interval and
acquisition-delay limits. On OK it returns one coherent sample. NOT_READY
denotes no new sample, including initial relative-origin establishment or
early polling when applicable; it is not zero velocity. DATA_LOSS does not
provide a valid sample or permit reconstruction of missing counts.
The interface performs no count or velocity estimation.

.. list-table::
   :header-rows: 1

   * - Field
     - Meaning
   * - position_counts (int64_t)
     - Signed relative cumulative wheel counts, with backend-defined origin.
   * - delta_counts (int32_t)
     - Signed count change over the reported interval.
   * - timestamp_us (uint64_t)
     - Acquisition time reference, microseconds.
   * - elapsed_us (uint32_t)
     - Interval for this sample, microseconds.
   * - position_rad (float)
     - Relative wheel angular position, radians.
   * - velocity_rad_s (float)
     - Signed net-average wheel angular velocity, radians/s.
   * - direction_source
     - MOTOR_DRIVER_DIRECTION_INFERRED or MOTOR_DRIVER_DIRECTION_MEASURED.

SetDirectionHint accepts only MOTOR_DRIVER_HINT_FORWARD or
MOTOR_DRIVER_HINT_REVERSE. This is a request for inferred feedback sign,
not a motor command or proof of measured direction. A backend without
hint capability implements the callback but returns UNSUPPORTED. A changed
hint requires the root to confirm its approved reversal/quiet-input
preconditions and old-interval sampling before the change. Concrete
requirements for invalidating feedback, idempotence and authorization
are in the backend contract. The interface neither changes the hint
implicitly nor interprets raw feedback direction.

Status and validation
---------------------

The source enum is ordered as below (OK = 0; successive values follow C enum
assignment). Names omit the MOTOR_DRIVER_ prefix except where useful.
The generic layer propagates any callback status unchanged; it does not
validate the returned enum or enforce backend operation-specific status
restrictions. The following meanings constrain conforming backends.

.. list-table::
   :header-rows: 1

   * - Status
     - Meaning
   * - OK
     - Successful operation; output published only when applicable.
   * - ERROR_INVALID_ARGUMENT
     - Invalid required pointer, incomplete/malformed binding, effort or hint; backend may reject its own invalid arguments.
   * - ERROR_NOT_INITIALIZED
     - Unbound view or backend not operational.
   * - ERROR_ALREADY_INITIALIZED
     - Binding a valid already bound view or backend lifecycle conflict.
   * - ERROR_BUSY
     - Backend/resource temporarily unavailable.
   * - ERROR_IO
     - Backend I/O failure (including unknown typed status mapped by adapter).
   * - ERROR_ACTUATION
     - Backend actuation dependency failure.
   * - ERROR_REVERSAL_REQUIRED
     - Requested transition violates reversal preconditions.
   * - ERROR_FAULTED
     - Backend fault latched; ordinary operations prohibited.
   * - ERROR_FEEDBACK
     - Backend feedback dependency failure.
   * - ERROR_NOT_READY
     - Feedback sample or authorization not yet ready.
   * - ERROR_DATA_LOSS
     - Feedback continuity cannot be established.
   * - ERROR_UNSUPPORTED
     - Requested capability unavailable.
   * - ERROR_DIRECTION_HINT_REQUIRED
     - Explicit compatible direction hint required before actuation.

SetEffort validates range first, GetEffort/Sample validate output pointer
first, SetDirectionHint validates enum first, and Stop checks binding
directly. CheckBinding then rejects NULL self, checks both-null unbound,
and validates all five callbacks and context before dispatch.
For all valid bound operations dispatch once and preserve view identity.
The generic layer does not check timing, interpret hardware failures,
automatically retry, or latch a hardware fault. It uses local temporary
outputs for GetEffort and Sample and copies to the caller only on OK,
even if a backend modified the temporary on error. It cannot protect
against arbitrary invalid addresses or a faulty backend accessing outside
a valid object. Non-overlap/lifetime rules are caller obligations.

Recovery and concurrency
------------------------

The root independently inhibits actuation on fatal actuation, feedback,
I/O or data-loss errors, handles deadlines and backend-defined recovery,
and does not assume Stop can recover a fault. NOT_READY, unsupported hint,
ordinary reversal/hint rejection and invalid arguments are distinct from
a fatal dependency failure. The root evaluates statuses and must follow the
concrete fault policy. No automatic retry or reactivation is performed.

All operations and binding changes, as well as competing direct backend
and shared-resource operations, shall be externally serialized. No heap,
vendor library or RTOS dependency is required. No ISR safety is promised;
the TM4C123 driver prohibits ISR calls. Caller-owned context and table
must outlive the binding; output objects must remain live, writable and
nonoverlapping for the call. Backend callbacks shall not retain temporary
output addresses. Verification: :ref:`motor-interface-verification-plan`.
