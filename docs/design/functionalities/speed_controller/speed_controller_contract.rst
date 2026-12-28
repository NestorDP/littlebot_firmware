.. _speed-controller-contract:

Speed Controller Contract
=========================

:Revision: 0.1
:Status: Proposed; implementation and acceptance pending
:Scope: One wheel; functionality layer; hardware- and RTOS-independent
:Requirements: :ref:`speed-controller-requirements`

Purpose and boundaries
----------------------

The Speed Controller regulates signed wheel angular velocity. Each instance
borrows one already-bound MotorDriver view and owns its independent
controller state. It consumes a reference in rad/s and a coherent
MotorDriverSample, calculates normalized signed effort and requests actuation
only under approved authorization. See :ref:`motor-interface-contract`,
:ref:`motor-interface-requirements` and :ref:`speed-controller-design`.

The Wheel Task orchestrates periodic calls, command freshness, queue
transport, synchronization, timing and escalation. The composition root
owns Motor/Encoder/PWM construction, lifetime, physical inhibit, independent
watchdog, calibration, reversal and system protection. The Speed Controller
does not access GPIO, PWM, Encoder or TivaWare directly, create tasks, call
FreeRTOS or integrate ROS/protobuf. It is not a safety-rated controller.

Proposed public operations
--------------------------

These are logical API signatures and data obligations for implementation review,
not existing header declarations or a committed ABI. Prefer Pattern A direct
typed caller-owned instance. The controller may later substitute the PI law
behind this unchanged behavioral boundary.

.. list-table::
   :header-rows: 1
   :widths: 24 76

   * - Operation (candidate name)
     - Result and obligations
   * - SpeedController_Init
     - Validate immutable config, borrowed bound MotorDriver and root-supplied services; initialize controller state to disarmed/hold without hardware Init or actuation. Reject invalid config or active re-init without mutation.
   * - SpeedController_Reset
     - Clear numerical history/authorization of an initialized inactive controller. No hardware call and no fault release; only use when root has independently established inhibit or verified the prior coast request and authorized hold.
   * - SpeedController_Step
     - Validate input and obtain one feedback acquisition; on an authorized nonzero reference calculate one bounded effort and invoke at most one normal actuation operation. Report actual status, sample validity and accepted effort validity.
   * - SpeedController_Coast
     - Request MotorDriver_Stop under serialization, reset numerical history; record accepted zero only on OK. Escalate failure; physical standstill is not implied.
   * - SpeedController_PrepareDirection
     - Optional explicit operation, for a root-approved changed inferred direction hint while inhibited/coasting; call MotorDriver_SetDirectionHint once, invalidate prior controller history and require fresh post-change authorization. Do not use to infer standstill.
   * - SpeedController_Deinit
     - Release controller-local binding/state only in root-confirmed quiesced safe shutdown; never unbind or deinitialize the borrowed MotorDriver. Reject unsafe or faulted teardown until root-controlled recovery permits it.

The final API must document parameter types, validation precedence, statuses,
output validity and lifetime. This document fixes the proposed behavior,
not the concrete struct layout. GetEffort/Stop/Sample/SetDirectionHint use
the existing portable MotorDriver types. The controller's Init/Reset/Deinit
are distinct from MotorDriver_Bind/Unbind.

Configuration and input
-----------------------

The immutable configuration contains a borrowed MotorDriver pointer, a
root-supplied monotonic 64-bit microsecond clock service and authorization
service, approved reference and effort limits, PI parameters (see
:ref:`speed-controller-mathematical-model`), acceptable acquisition intervals
and feedback maximum age, numerical and deadline bounds. Values are TBD
until characterization; invalid/unapproved configurations prevent arming.
All inputs, outputs and storage must remain live/nonoverlapping during calls;
no heap allocation or retained temporary output pointers. Caller serializes
complete operations across both wheel backends and shared resources.

Step input: signed wheel reference rad/s, explicit arm/permit state,
local command timestamp/validity window, sequence/session identity and
cycle release/deadline in the root clock domain, confirmed by the Wheel Task. Zero reference requests coast; no active
braking is defined. Reject NaN, infinity, invalid ranges, unapproved config,
invalid/expired command, clock regression or failed authorization; never
clamp an invalid external reference into a valid command. A bounded valid
reference may be limited only according to the approved controller policy.
Input validity must not itself imply physical permission.

At each eligible cycle, inside the serialized transaction the controller
calls its injected clock immediately before MotorDriver_Sample. The clock
service returns local monotonic microseconds, not an RTOS tick count or a
remote sender timestamp. The root also supplies a bounded, nonblocking
authorization check evaluated immediately before nonzero effort; it must
confirm command expiry, sample age, cycle deadline, reversal policy,
independent inhibit and current arm generation. An independent root watchdog
must handle a missed/stalled call; software permission alone is not
physical protection.

Output and status
-----------------

A Step with valid output storage produces one diagnostic result containing
controller state/status, last relevant MotorDriverStatus (when any), command
identity, reference, sample_valid and the coherent sample on successful
acquisition, effort_valid and accepted effort only when confirmed by a
successful SetEffort/Stop, and reason code. Sample validity is not proof of
freshness; expose timestamp and reason when an acquired sample cannot be used.
An invalid required pointer returns INVALID_ARGUMENT without modifying
caller output or invoking MotorDriver. Other valid-output unsuccessful
cycles report failure diagnostics with no fabricated measurement or accepted
effort. A retained last valid observation must be marked historical and
must not be presented as a new sample.

The proposed controller statuses are semantic categories, not assigned C
enum values:

.. list-table::
   :header-rows: 1

   * - Category
     - Meaning / caller action
   * - OK_TRACKING
     - Valid accepted actuation from a fresh, authorized sample; even zero effort due to saturation may be a valid tracking cycle.
   * - OK_COAST
     - Stop accepted; logical effort zero, no inference of physical standstill.
   * - HOLD
     - No permission for nonzero actuation (not armed, expired command, invalid/rejected input, missing or stale feedback, blocked reversal/hint, or deadline); reset/hold integrator and request coast if possible.
   * - FAULT
     - Fatal dependency error, unsuccessful Stop, invalid operational binding/clock or internal numerical failure; inhibit via root, latch local fault and require controlled recovery.
   * - INVALID_ARGUMENT / NOT_INITIALIZED / ALREADY_INITIALIZED
     - Rejected lifecycle/API call, no normal actuation; root must ensure an invalid call is not relied on to stop an already active wheel.

MotorDriverStatus handling
--------------------------

.. list-table::
   :header-rows: 1
   :widths: 38 62

   * - MotorDriver outcome
     - Controller policy
   * - OK (Sample)
     - Validate timestamp, elapsed interval, direction_source, finite quantities and freshness; use only coherent current observation.
   * - NOT_READY (Sample)
     - Initial origin/early acquisition; not zero velocity. No new actuation; request coast and reset controller history. Retry only on later periodic cycles within approved timing and independent inhibit policy.
   * - NOT_READY, DIRECTION_HINT_REQUIRED, REVERSAL_REQUIRED (SetEffort)
     - No new effort was accepted under the concrete contract. Request coast, transition to hold, reset numerical history and notify root. Never automatically change a hint, reverse or retry actuation in the same cycle.
   * - UNSUPPORTED (explicit hint)
     - Root-selected measured-direction backend may report unsupported; no automatic hint emulation. Unexpected lack of a required capability blocks arming.
   * - IO, ACTUATION, FEEDBACK, DATA_LOSS, FAULTED
     - Fatal dependency fault: preserve original error, invalidate claimed effort, latch fault and request independent root inhibit and controlled recovery. Do not invoke ordinary Stop on a known faulted backend.
   * - Unexpected status (invalid binding, invalid backend argument, BUSY, unexpected UNSUPPORTED or other undocumented result)
     - Treat conservatively as fault pending diagnosis; no automatic retry. Root inhibits and recovers using backend ownership rules.

For a non-fatal hold the controller may invoke one Stop, not a second effort
or hint. Failure of Stop is fatal; preserve primary and cleanup status where
distinct. No unbounded loops, repeated retries or automatic fault clearance.
Root must independently inhibit when Stop cannot be proven accepted or the
control period is missed. The Motor backend's quiescence procedure remains
authoritative.

Lifecycle
---------

.. list-table::
   :header-rows: 1

   * - State
     - Meaning
   * - UNINITIALIZED
     - No operational controller or MotorDriver ownership.
   * - HOLD / DISARMED
     - Initialized, no nonzero authorization; controller history reset.
   * - TRACKING
     - Fresh valid command and feedback plus root authorization. Only successful actuation establishes this state.
   * - REVERSAL_PENDING
     - Coast requested; opposite direction/hint needs root-approved protection and fresh feedback. No automatic reversal.
   * - FAULT
     - Local fault latched; no normal operations. Root inhibits, quiesces and performs controlled backend recovery before explicitly reinitializing controller.

Rearm from HOLD or REVERSAL_PENDING requires a current command, fresh sample
and root authorization in the current arm generation; timeout or fault must
not auto-rearm from queued old commands. Reset cannot clear FAULT by itself.
No measured standstill may be derived from zero command or a single zero
sample. Clock/direction Encoder sign is inferred; do not treat it as
measured direction. When changed hint is explicitly authorized, prior
feedback authorization is invalidated; require new valid feedback before
nonzero effort. The backend owns the precise hint rules.

Verification
------------

See :ref:`speed-controller-verification-plan`. No test execution, tuned gains,
physical protection approval or hardware acceptance is asserted by this draft.
