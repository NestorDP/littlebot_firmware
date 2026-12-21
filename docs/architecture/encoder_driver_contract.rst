.. _encoder-driver-contract:

Encoder Driver Contract
=======================

:Document ID: LBF-ENC-CON-001
:Revision: 0.1
:Date: 2026-12-21
:Status: Proposed; pending maintainer decisions and hardware confirmation
:Scope: Littlebot firmware Encoder backend, TM4C123GH6PM / TivaWare
:Requirements: :ref:`encoder-requirements`
:Review: :ref:`encoder-hardware-review`, :ref:`encoder-baseline-review`

1. Purpose and responsibilities
-------------------------------

The driver measures incremental wheel rotation from one allocated QEI module
and exposes a status-bearing, timestamped sample. It is a Pattern A module
under the Littlebot C Abstraction Standard: direct typed functions, caller
storage, static resource ownership, no operation table, dynamic allocation,
FreeRTOS or TivaWare headers in its public API. A future Motor module
borrows an initialized Encoder, and a later MotorDriver interface may use
Pattern B. The Encoder shall not actuate the L298N, modify PWM, implement a
PID, perform odometry or implement communication.

This contract and the separately identified requirements are a single
proposed baseline. Values that depend on HW-01 through HW-08 are integration
configuration, not assumed defaults. The initial profile selection is a
blocking decision. Host tests can use explicitly labeled synthetic profiles
and calibration values.

2. Proposed public API
----------------------

The public header is ``include/littlebot_hal/hardware_driver/encoder_tm4c123_tivaware.h``.
The following declarations specify the proposal, not an implemented header.
The ``EncoderTm4c123`` structure will be defined in the header for static
allocation, with implementation-private members.

.. code-block:: c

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

   typedef enum {
       ENCODER_SIDE_RIGHT = 0,
       ENCODER_SIDE_LEFT,
       ENCODER_SIDE_COUNT
   } EncoderSide;

   typedef enum {
       ENCODER_MODE_CLOCK_DIRECTION = 0,
       ENCODER_MODE_QUADRATURE
   } EncoderMode;

   typedef enum {
       ENCODER_HINT_NONE = 0,
       ENCODER_HINT_FORWARD,
       ENCODER_HINT_REVERSE
   } EncoderDirectionHint;

   typedef enum {
       ENCODER_DIRECTION_INFERRED = 0,
       ENCODER_DIRECTION_MEASURED
   } EncoderDirectionSource;

   typedef struct {
       EncoderSide side;
       EncoderMode mode;
       uint32_t counts_per_wheel_rev;
       uint32_t min_sample_interval_us;
       uint32_t max_sample_interval_us;
       uint32_t max_count_rate_hz;
       bool invert_count;
       bool forward_level_high;
       EncoderDirectionHint initial_hint;
   } EncoderTm4c123Config;

   typedef struct {
       int64_t position_counts;
       int32_t delta_counts;
       uint64_t timestamp_us;
       uint32_t elapsed_us;
       float position_rad;
       float velocity_rad_s;
       EncoderDirectionSource direction_source;
   } EncoderTm4c123Sample;

   EncoderTm4c123Status EncoderTm4c123_Init(
       EncoderTm4c123 *self, const EncoderTm4c123Config *config);
   EncoderTm4c123Status EncoderTm4c123_Sample(
       EncoderTm4c123 *self, uint64_t now_us,
       EncoderTm4c123Sample *sample);
   EncoderTm4c123Status EncoderTm4c123_SetDirectionHint(
       EncoderTm4c123 *self, EncoderDirectionHint hint);
   EncoderTm4c123Status EncoderTm4c123_Deinit(EncoderTm4c123 *self);

Use ``<stdbool.h>`` and ``<stdint.h>`` types. Validate enum domains explicitly
before indexing a private hardware table. Right/left values deliberately
match the Motor side values; they remain distinct typed enums to avoid
coupling this driver to Motor. Explicit mapping is required at the
composition root.

3. Configuration and preconditions
----------------------------------

* ``self`` is valid, writable, zero-initialized before first use; instance
  address is stable while owned, even on partial Init. Config and output
  storage do not overlap instance storage; callers shall not modify
  implementation members, copy or move an owned instance.
* ``counts_per_wheel_rev > 0`` is calibrated effective hardware counts,
  not automatically raw encoder PPR. Both interval limits and
  ``max_count_rate_hz`` are nonzero, min <= max. Define
  ``B(dt) = ceil(max_count_rate_hz * dt / 1000000)``, calculated using
  unsigned 64-bit arithmetic. Require ``B(max_sample_interval_us) <
  2147483648``. Count-rate configuration must conservatively bound all
  edge motion including acquisition timestamp uncertainty.
* The caller supplies a monotonic, non-wrapping microsecond timestamp
  (64-bit), captured immediately before the serialized Sample call, with a
  characterized maximum delay to the QEI position read. No assumption of a millisecond FreeRTOS tick equaling
  one microsecond; time conversion, jitter and rollover extension belong
  to the root. Use measured acquisition age/error bounds.
* Profile C requires initial_hint FORWARD or REVERSE, known safe
  external direction wiring and approved GPIO polarity. The root
  inhibits actuation and ensures no phase-A edges during initial
  configuration and any changed hint. Profile Q requires initial_hint
  NONE and forward_level_high false (unused); invert_count maps raw
  increasing/decreasing counts to vehicle forward/reverse per side.
* An enum within the public domain but not supported on the approved
  board shall be rejected with ERROR_UNSUPPORTED before ownership or I/O.
  No runtime mode changes or arbitrary pin config.
* Root coordinates peripheral clocks, board allocation and physical
  inhibit during configuration, fault and deinitialization. Public
  operations, including across both Encoder instances and any shared
  GPIO register configuration, shall be serialized at the system level.
  This is not a thread-safe or ISR-callable API.

4. Lifecycle and status rules
-----------------------------

U = unowned (zero-initialized or after successful Deinit);
I0 = initialized but no sampling origin; I1 = initialized with origin;
F = owned, faulted. Argument validation precedes all other checks. For
Init: invalid argument, own fault, own initialized, unsupported mode,
side busy, then hardware preparation. For Sample/SetDirectionHint:
invalid argument, own fault, unowned, then operation-specific checks.
Deinit accepts F. Check pointer identity and side ownership before
hardware operations. A caller that violates object-storage requirements
is outside the contract (arbitrary pointers cannot be validated in C).

.. list-table:: Behavior with valid arguments
   :header-rows: 1
   :widths: 20 20 20 20 20

   * - Operation
     - U
     - I0
     - I1
     - F
   * - Init
     - OK -> I0, or BUSY/UNSUPPORTED -> U, IO -> F if claimed
     - ALREADY_INITIALIZED
     - ALREADY_INITIALIZED
     - FAULTED
   * - Sample
     - NOT_INITIALIZED
     - Establish origin; NOT_READY -> I1 (or IO/DATA_LOSS -> F)
     - OK; NOT_READY if early; IO/DATA_LOSS -> F
     - FAULTED
   * - SetDirectionHint
     - NOT_INITIALIZED
     - OK in C, UNSUPPORTED in Q; IO -> F
     - Same as I0
     - FAULTED
   * - Deinit
     - NOT_INITIALIZED
     - OK -> U; IO -> F
     - OK -> U; IO -> F
     - OK -> U on recovery; IO -> F

Error names in the table omit the prefix ``ENCODER_TM4C123_ERROR_``.
An invalid argument or rejection due to ownership, unsupported mode or
lifecycle does not alter outputs, counters, ownership, history, direction
pins or other instances. A faulting acquisition may change only affected
instance fault state; hardware counting may continue until Deinit. Sample writes its output
only on OK. NOT_READY on first Sample intentionally latches the origin
and timestamp; NOT_READY for an early subsequent call does not advance
history. Runtime fault returns no sample and retains ownership until
controlled Deinit; subsequent operations return FAULTED. Deinit after a
partial Init uses progress flags; it must not access unready/unconfigured
resources. No status asserts that the motor has actually stopped.

5. Initialization and resource management
-----------------------------------------

One instance claims its fixed side, QEI peripheral and assigned pins.
A competing owner is rejected before touching any peripheral.
Initialization copies configuration and sets sampling state I0.
After claiming the side, enable each needed peripheral and perform a
bounded ready check (proposed maximum 100,000 polls per peripheral;
time bound characterized separately). No task delay, busy wait without
a finite bound or global clock reconfiguration.

Use QEI position integration with maximum position UINT32_MAX, ignore
index, and no QEI timer/velocity interrupts in this proposed design.
Configure pin mux and protected PD7 using masked operations. Disable
QEI and its interrupt sources while programming. Clear owned pending
status and reset position to zero before enabling QEI; leave velocity
capture disabled. Profile C preloads output latch to approved initial
hint before setting output mode, with wiring verified; profile Q shall
not configure PC7/PF4 as outputs. Configure everything before allowing
the input to move.

Deinit disables QEI velocity capture/interrupts and position integration
if initialized far enough; clear relevant pending flags, place owned
direction output, if configured, in the board-approved safe input
state. Leave shared peripheral clock gates enabled, do not reset GPIO
ports, and do not modify another owner's pins. Restore PD7 commit
protection in accordance with approved board policy. Successful Deinit
clears instance state and releases its side. If observable readiness
prevents required cleanup, return IO, retain ownership and require
root-controlled recovery. Void vendor calls do not furnish an arbitrary
failure indication; distinguish detectable failures from unverified
electrical behavior.

6. Measurement and numerical semantics
--------------------------------------

Sample is nonblocking except bounded register access. In I0, perform the same readiness and raw quadrature-error checks
as I1, then read raw QEI position and set it and now_us as the relative origin; accumulated
counts zero; return NOT_READY. Motion before the first sample is excluded;
root starts acquisition before actuation. In I1:

#. Reject a regressed timestamp as DATA_LOSS (latch F). Equal timestamp
   or dt below min: NOT_READY, no register read or history advance.
   dt above max: DATA_LOSS, latch F.
#. Read the selected QEI position once (plus readiness/error checks).
   In Q check the documented raw quadrature error flag before/after the
   position read; detected error latches DATA_LOSS. Do not clear a
   detected error and publish a normal sample. A hardware error detected after the second check is handled at the
   next acquisition; this is not a guarantee of error-free physical edges.
   No per-window capture is implied by the hardware direction register.
#. Let ``u`` be unsigned 32-bit modular subtraction current - previous.
   If u equals 0x80000000, displacement is ambiguous -> DATA_LOSS.
   Otherwise signed raw delta = u for u < 0x80000000, or
   (int64_t)u - 4294967296 for u > 0x80000000. Negate in signed 64-bit
   arithmetic if invert_count. Do not cast an out-of-range unsigned
   value to a signed integer or perform signed arithmetic overflow.
#. If absolute delta exceeds B(dt), or extending the int64 cumulative
   position would overflow, latch DATA_LOSS. The observed net-delta
   test is not proof that multiple wraps or extra pulses did not occur;
   the physical rate bound and time contract are essential.
#. Let C be effective counts per wheel revolution, p the extended
   counts since the origin, d signed delta and dt measured microseconds.

   .. math::

      \theta = 2\pi\frac{p}{C}, \qquad
      \bar{\omega} = 2\pi\frac{d}{C}\frac{10^6}{dt}

   Use signed delta for net average velocity; a reversal within a window
   may have zero net velocity despite motion. There is no instantaneous
   speed, absolute shaft position, wheel distance or stall detection.
   Output raw counts remain exact, angle and velocity are finite
   single-precision approximations. For host comparison use a double
   reference and absolute/relative tolerance
   ``max(1e-6, 2e-6 * abs(reference))`` in the reported units; physical
   measurement error is separate. Do not use float position subtraction
   to derive displacement.
#. Commit the new raw position, timestamp, cumulative counts and entire
   output only on success. ``elapsed_us`` is dt and ``timestamp_us`` is
   now_us for the same snapshot. Direction source is INFERRED in C or
   MEASURED in Q; zero delta yields exactly zero velocity.

Position is relative, signed, and unwrapped within the stated continuity
assumptions. Integrator overflow is detectable only within the numerical
and rate limits above. A new lifecycle establishes a new relative origin;
no hidden reset/zero API. A fault therefore represents a discontinuity
and the Motor/odometry consumer must not splice epochs as one trajectory.

A sample is fresh at completion; the consumer shall enforce an approved
age at point of use and propagate acquisition failures without representing
them as zero speed, a stopped wheel, or the last sample as current.
No disconnected-sensor, frozen-input, missed-edge or overspeed diagnosis
is guaranteed by a zero delta or QEI status alone.

7. Direction hint policy
------------------------

SetDirectionHint accepts only FORWARD/REVERSE; NONE and other values
are INVALID_ARGUMENT. In Q return UNSUPPORTED without touching GPIO.
In C the same hint is idempotent (no GPIO access); a changed hint writes
only the assigned pin to the level configured by forward_level_high,
after readiness checks. The root shall only change it with externally
verified no pulse edges and an approved reversal/standstill policy.
Sample before changing the hint if recording the final old-direction
interval. Keep the last hint during coast; do not replace measured
velocity with command magnitude or assume motor Stop establishes
standstill. The hint is not motor direction measurement or actuation.

Inferred sign is invalid if shaft motion contradicts the hint; a
single-channel sensor cannot detect that inconsistency. Applications
that require measured signed direction shall reject INFERRED samples
or use a qualified independent direction source. No automatic sign
claim is made when direction is unknown.

8. Integration gates
--------------------

See :ref:`encoder-design` for backend design and migration, and
:ref:`encoder-verification-plan` for review, unit, component and target
verification. Prior to implementation approve the candidate acquisition
API and selected board profile. Prior to powered operation close HW-01
through HW-08 with evidence and approve the Motor safety/integration
policy. The initial implementation shall not change the existing Motor
contract or define the generic MotorDriver interface.
