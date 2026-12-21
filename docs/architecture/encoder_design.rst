.. _encoder-design:

Encoder Driver Design and Integration
=====================================

:Document ID: LBF-ENC-DES-001
:Revision: 0.1
:Status: Proposed design; no implementation changes in this baseline
:Contract: :ref:`encoder-driver-contract`

1. Component allocation
-----------------------

Follow Pattern A as used by Motor and PWM. The proposed file layout is::

   include/littlebot_hal/hardware_driver/encoder_tm4c123_tivaware.h
   src/littlebot_hal/hardware_driver/encoder_tm4c123_tivaware.c
   tests/unit/test_encoder_tm4c123_lifecycle.c
   tests/unit/test_encoder_tm4c123_config.c
   tests/unit/test_encoder_tm4c123_sample.c
   tests/unit/test_encoder_tm4c123_direction.c
   tests/unit/test_encoder_tm4c123_faults.c
   tests/unit/test_encoder_tm4c123_isolation.c
   tests/unit/test_mock_qei.c
   tests/unit/test_motor_encoder_integration.c  (next milestone)

The implementation uses a private constant table indexed by validated
EncoderSide: QEI peripheral/base, phase GPIO peripheral/base/masks and
mux constants, optional direction peripheral/base/mask, PD7 handling.
Private owner slots are keyed by side; an owner pointer is used solely
for resource and identity checks. There is no global measurement state,
global ISR callback, or dependency on the old header. The caller stores
instances statically; the instance members are implementation details.

.. list-table:: Proposed per-instance state (not an ABI commitment)
   :header-rows: 1
   :widths: 35 65

   * - Field
     - Purpose
   * - config
     - Copied immutable calibration, side and timing limits.
   * - initialized / faulted / progress flags
     - Track successful init and partially configured resources; owner table
       is authoritative for resource reservation.
   * - origin_valid
     - False after Init; first Sample establishes zero/origin.
   * - last_raw_position
     - Previous uint32 QEI counter reading.
   * - last_timestamp_us
     - Previous accepted acquisition time.
   * - accumulated_counts
     - Checked int64 signed position relative to origin.
   * - hint
     - Last configured C-mode direction, not a direction measurement.
       NONE in Q.

Private helpers: IsValidSide, IsValidConfig, IsOwned,
WaitPeripheralReady, PreparePhasePins, PrepareDirectionPin,
ConfigureQei, DecodeDelta, CheckDeltaBound, ExtendPosition,
BuildSample and ReleaseHardware. Keep arithmetic testable through
the public API and ordinary register substitutes; do not expose a
test-only mutation function in the production public API.

2. Hardware programming sequence
--------------------------------

For each selected side, with motor independently inhibited:

#. Validate configuration and supported profile, claim ownership.
#. Enable necessary QEI/GPIO clocks; wait with a bounded readiness
   helper. Complete all readiness checks before register access.
#. Disable QEI, its velocity capture and interrupt sources. Clear only
   its pending flags; do not install runtime interrupt vectors or
   enable NVIC lines. Coordinate any legacy handler removal during
   migration; startup leaves these vectors at default in the inspected
   source. Do not globally disable interrupts or use FreeRTOS APIs.
#. In C, prepare direction-output latch before enabling output. This
   requires physically approved safe output hardware and no active
   pulse edges. Q uses external A/B signals only.
#. Unlock/commit PD7 as appropriate; configure only selected input
   bits and their alternate mux. Restore unrelated GPIO register fields
   and approved commit protection.
#. Configure QEI in selected mode, no swap (invert in software), no
   index reset, maximum UINT32_MAX. Use capture-A for C and capture
   A/B for Q, verify exact TivaWare constants/API behavior before coding.
   Program approved noise filter settings (initial proposal filter
   disabled unless rate/noise review approves it); clear position.
#. Enable QEI position integration, keep hardware velocity timer and
   interrupt generation disabled. Publish initialized state. The root
   calls Sample before enabling actuation.

Use the exact 2.2.0.295 DriverLib APIs and documented register semantics.
Where a vendor function is void, do not invent return-value error paths.
MMIO access must be behind private helpers or mockable substitutes.
Readiness alone is not evidence of electrical pin correctness.

On partial failure, record progress, latch fault, retain claim and allow
Deinit to clean only resources known safe. Root independently inhibits
actuation. Deinit first checks accessibility for work that remains,
disables owned QEI hardware if configured, clears relevant status,
puts C direction output into approved safe input state, and releases
the owner only after completing cleanup. Leave shared GPIO clocks and
other pins unchanged. If all progress flags are clear, software claim
can be released without touching unready peripherals.

3. Sampling strategy decision
-----------------------------

The proposed reference architecture uses the QEI position integrator
plus caller-supplied actual timestamps. No asynchronous interrupt data
publication is needed; caller serialization covers raw read, direction
operations and history. This avoids the legacy 500 ms velocity window
and an ISR/task snapshot race. Position and mean velocity are derived from
the same count delta and elapsed time. It permits testing without a
scheduler or fake global ISR state.

Trade-offs: low-speed velocity is quantized at short intervals; net
displacement loses information about motion that cancels within a sample;
timing uncertainty from timestamp capture and register read must be
bounded. Hardware velocity capture would report edge magnitude rather
than net signed velocity and require separate timestamp and coherency
semantics. An edge-period estimator can help low-speed control but is
out of scope. The choice and interval limits must be approved, not inferred
from the 150 ms placeholder task delay.

For 32-bit modular delta, perform unsigned arithmetic and widen before
signed conversion. The following algorithm illustrates one wrap;
it is pseudocode, not a complete production implementation::

   u = uint32(current - previous)
   if u == 0x80000000: reject ambiguous delta
   raw = int64(u) if u < 0x80000000 else int64(u) - 4294967296
   d = -raw if invert_count else raw
   if abs(d) > B(dt): reject data loss
   if (d > 0 and p > INT64_MAX - d) or
      (d < 0 and p < INT64_MIN - d): reject data loss
   p_next = p + d

Example for a synthetic 40 counts/rev, rate and interval allowing 5
counts: previous = 0xFFFFFFFD, current = 0x00000002 -> +5, or
previous = 0x00000002, current = 0xFFFFFFFD -> -5 before inversion.
At dt = 100,000 us, a +5 delta yields approximately +7.85398 rad/s
and +0.785398 rad of relative displacement. These are software test
vectors, not calibrated hardware claims.

4. Composition and Motor integration roadmap
--------------------------------------------

Current Motor v0.3 owns only actuation (one bridge, PWM channel,
direction GPIOs); it does not measure motion. Keep this baseline
unchanged while developing Encoder in isolation. Proposed next-stage
composition::

   Composition root (static ownership, clock, locks, inhibit)
     +-- shared PwmTm4c123
     +-- left EncoderTm4c123  (QEI0)
     +-- right EncoderTm4c123 (QEI1)
     +-- left MotorTm4c123  -- borrows left PWM channel + Encoder
     +-- right MotorTm4c123 -- borrows right PWM channel + Encoder

   Wheel controller --> Motor (command + status)
                           |--> PWM + bridge GPIO (actuation)
                           +--> Encoder (timestamped acquisition)

#. Approve hardware profile and calibration and the proposed Encoder API.
#. Implement and verify Encoder independently; start with host mocks and
   logic-level stimulus, not powered motors.
#. Revise Motor contract in a separate change. Add an explicit borrowed,
   initialized Encoder of the same side to Motor config; root owns both
   lifecycles. Reject mismatched/uninitialized/unsupported Encoder before
   committing Motor ownership. Define exact status adaptation, sample
   propagation and ownership before changing Motor header/code.
#. Add one Motor feedback acquisition operation that forwards the complete
   Encoder sample/status (position, velocity, timestamp and sign quality).
   Read commands via existing GetEffort; never interpret effort as speed.
   Coordinate C-mode hint with the approved direction/standstill policy
   before reactivation, retaining hint during coast. If Q, no direction
   output action. An Encoder fault inhibits closed-loop command acceptance
   under an approved system policy; no claim that an Encoder error alone
   disables a bridge. Reverify all Motor and PWM requirements.
#. Add a hardware-agnostic MotorDriver interface (Pattern B) only after
   the backend operations and failure policy stabilize. Test with real
   Motor/PWM/Encoder and substitutes for controller-level unit tests.
   No Encoder ops table is required just for polymorphism of the Motor.

Root startup order: establish hardware safe/inhibit, set clocks,
initialize PWM, initialize each Encoder, establish sampling origins,
initialize Motor with dependencies, run scheduler/enable actuation only
when all required interlocks and feedback are valid. Shutdown: quiesce
consumers, independently inhibit, stop/deinit Motor, deinit Encoder
and finally shared PWM. Exact Motor dependency transitions and control
policy must be specified in that later baseline.

5. Legacy migration
-------------------

.. list-table:: API migration guidance
   :header-rows: 1
   :widths: 40 60

   * - Old entry/state
     - Proposed replacement
   * - EncoderInit / EncoderRightConfigure / EncoderLeftConfigure
     - Two caller-owned instances and Init with per-side config/status.
   * - EncoderVelocityRightValue / EncoderVelocityLeftValue
     - Sample once per side; consume velocity_rad_s on OK. Sign
       semantics change from magnitude to signed net average.
   * - EncoderPositionRightValue / EncoderPositionLeftValue
     - Same successful sample's position_rad / position_counts.
       No accidental 41-count wrap or ambiguous implicit calibration.
   * - EncoderSetPositionDirection
     - SetDirectionHint only for approved C profile. Q needs no hint.
   * - EncoderRightHandler / EncoderLeftHandler
     - Remove under proposed polling design; verify no dangling vector or
       registration before deleting legacy code.
   * - Header-level static volatile fields, macros
     - Per-instance state, typed enums and copied validated calibration.
   * - Raw include of driverlib / inc in header
     - Confine vendor dependencies to backend implementation.

Audit include/call sites, startup and Makefile before deleting old files.
The Makefile discovers project .c sources recursively, so retaining both
drivers risks duplicate hardware ownership even if symbol names differ.
Migration must not introduce a parallel legacy owner. Current task source
has feedback/control calls commented out and the task creation path passes
side_left to both named tasks; fix task composition in a separate milestone.
Do not treat queue/protobuf float fields as a valid status/freshness channel;
later communication contract must carry faults/quality/age explicitly.

6. Build and test approach
--------------------------

Extend the current Unity host suite and TivaWare mock framework with
QEI position/state, raw error flags, readiness, GPIO mux/unlock, direction
pin, call ordering and side-specific isolation. Test the mock itself.
Model full uint32 counter wrap and error injection explicitly; do not
simulate physics as proof of correct target wiring. Production Encoder
is linked into CT tests together with real applicable components, not
replaced by a mock Encoder there.

Proposed Makefile additions (not present at reviewed commit):
``make test-encoder``, ``make test-encoder-component``,
``make coverage-encoder`` with a filter on the new production source;
update the all-suite and coverage component list. Retain strict C11
host flags and ASan/UBSan. Target at least 85% line and branch coverage
for the Encoder production file, consistent with Motor's current
threshold; inspect all uncovered error and boundary paths, not merely
the percentage. The later Motor-Encoder CT target is separately scoped.
Use formatter, clang-tidy, strict ARM build and generated Doxygen/Sphinx
as appropriate; none of these is by itself MISRA compliance certification.
