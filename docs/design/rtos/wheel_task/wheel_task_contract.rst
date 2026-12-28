.. _wheel-task-contract:

Wheel Task Contract
===================

:Revision: 0.1
:Status: Proposed
:Scope: FreeRTOS integration of one Speed Controller per wheel
:Requirements: :ref:`wheel-task-requirements`

Purpose
-------

A Wheel Task executes a periodic speed-control cycle for exactly one
physical side. It receives the desired wheel velocity from the Serial
Task, invokes its own Speed Controller, publishes coherent wheel feedback
and state, and emits bounded diagnostic events. The left and right tasks
are separate instances of the same implementation, not separate copies
of the task algorithm.

The Wheel Task is the RTOS adapter of :ref:`speed-controller-contract`.
The controller alone uses the MotorDriver view during normal wheel
operation; the task does not call PWM, GPIO, Encoder, physical Motor
or MotorDriver operations directly. The composition root constructs and
owns those resources, the controller/view lifetimes, independent inhibit
and watchdog, reversal protection, command authorization and recovery.

Task lifecycle and composition
------------------------------

Proposed operations (not existing C declarations):

.. list-table::
   :header-rows: 1

   * - Operation
     - Contract
   * - WheelTask_Create / root initialization
     - Validate explicit side, corresponding controller, distinct queue handles, period, services and configuration. Create one task per side with stable caller-owned context. Return creation failure without partially enabling actuation; root inhibits and unwinds only resources it created.
   * - WheelTask_Run
     - One periodic task entry consuming command, acquiring shared guard, calling controller and publishing diagnostic status as below.
   * - WheelTask_RequestShutdown
     - Root first inhibits physical actuation, signals task, waits for bounded acknowledgement after last guarded transaction and coast request where permitted. Root coordinates quiescence of both wheel tasks and other shared users.
   * - WheelTask_Destroy / root teardown
     - After confirmed quiescence, release task/queue resources according to ownership; root controls controller shutdown, view unbinding and backend Deinit. Never delete a live task holding the guard or release a borrowed backend prematurely.

Controller initialization and backend bind occur before task use. Start
in DISARMED/HOLD, safe even with empty queues. The root verifies successful
creation of both tasks and queues before any arming. On failure, leave
inhibited; do not run one side accidentally. A task shutdown timeout is a
system fault, not authorization to force-delete a live hardware caller.
No normal task may automatically clear a fault or start powered motion.

Command contract
----------------

The diagram's cmd_vel_r and cmd_vel_l are independent per-side command
mailboxes. The Serial Task validates/decodes requests, assigns local
receipt time using the same root clock domain, converts units if necessary,
and publishes one complete record per wheel. The Wheel Task validates again
before use. The following are proposed logical fields; wire format, queue
typedefs and exact field widths other than the specified time/identity
types are subject to integration review.

.. list-table::
   :header-rows: 1

   * - Field
     - Meaning
   * - reference_rad_s
     - Finite signed commanded wheel angular velocity, rad/s; checked against approved limit.
   * - received_us (uint64_t)
     - Local monotonic time when the command was accepted at the producer, not dequeue time or PC clock.
   * - command_sequence (uint64_t)
     - Strictly increasing within a producer session; no wrap within active session.
   * - session / arm generation
     - Root-issued identity to reject stale commands or unauthorized rearming after reset/fault/timeout.
   * - enable / command validity
     - Explicit request/validity information; not itself a physical authorization.

Use latest-value semantics: one mailbox per side, producer overwrites
older unpublished command, consumer snapshots the latest available record
without waiting. Configure queue depth one for overwrite; never apply
overwrite semantics to a multi-element queue without a reviewed alternative
and bounded behavior. A zero-block receive or equivalent coherent read
returns at most one new record. Preserve producer timestamp/sequence when
no new message arrives. Keep only current valid command until approved
timeout; reject duplicates, out-of-order, invalid side/session/time or
nonfinite/out-of-range records deterministically without refreshing age.
Invalid commands shall not cause new actuation; proposed default is
hold/inhibit and require a valid new authorized command. Do not refresh a
stale command simply because it was re-read. The command watchdog uses
local time and configured timeout, not queue receipt tick or remote time.
On expiry command coast, clear authorization and require a fresh command
with root-approved rearm; do not auto-resume from a previously queued record.

The protocol may update both wheel mailboxes from one frame; each wheel's
feedback/control is independent. Atomic two-wheel command activation, if
required for vehicle motion safety, is a separate system-level policy
(e.g. shared generation/commit) to be approved before powered operation;
two independent mailbox writes are not atomic across wheels.

Status and logging contract
---------------------------

The diagram's stat_r[2] and stat_l[2] represent wheel velocity and position
feedback. Interpret them as two logical quantities in one coherent status
record, not a mandatory queue depth of two or an unmarked pair of floats.
A single record prevents a position from one sample being paired with a
velocity from another. Publish latest status without blocking the control
loop.

.. list-table::
   :header-rows: 1

   * - Field/group
     - Meaning
   * - side, cycle sequence, publication timestamp
     - Identify the wheel, cycle and status production time.
   * - command identity, reference, age/validity
     - Identify the command used; do not imply authorization from receipt.
   * - velocity_rad_s, position_rad
     - Coherent feedback quantities from one successful MotorDriverSample.
   * - sample_valid, sample_timestamp_us, sample age, direction_source
     - Validity, origin time and inferred/measured provenance; no fake zeros for invalid feedback.
   * - accepted_effort, effort_valid
     - Confirmed logical effort or zero only on successful actuation/coast; not measured current or speed. Unknown on failed operation.
   * - controller/task state, controller status, MotorDriverStatus when present, reason
     - Tracking/hold/fault, primary and applicable Stop error, timeout/reversal/timing fault.
   * - counters
     - Missed release/deadline, lock/queue/log failures as applicable.

Publish every completed cycle as one latest-value record, including invalid
or unavailable feedback with explicit validity markers. An old observation,
if retained for diagnostics, carries its original timestamp and is marked
historical; never masquerade as a new sample or represent NOT_READY as zero
velocity. Serial Task consumes coherent latest records and maps the fields
to its versioned protocol; any legacy fields without invalidity or timestamp
support require explicit compatibility policy, not silent conversion.

Log_queue is shared by tasks. Use bounded, nonblocking event submission
after releasing hardware serialization; if full, drop according to approved
logging policy and increment a counter. Fault notification and independent
inhibit must not depend on logging or status queue capacity, a UART lock,
or a responsive Serial Task. A sticky fault/health indication and root
watchdog exist independently of telemetry.

Scheduling, concurrency and protection
--------------------------------------

Each task uses periodic release against a tick phase (installed FreeRTOS
delay-until API); record actual release/start/finish and use the injected
64-bit monotonic microsecond clock for age, sample time and deadline checks.
Do not derive control integration time from the nominal period. Bound
queue and lock work; no unbounded blocking in a control cycle. A shared
root-managed serialization guard covers the complete controller transaction,
all calls on both Motor instances/views and related shared PWM/Encoder/GPIO
and root lifecycle accesses. No blocking queue sends, serial I/O, log sinks,
or nested recovery inside this guard. Clock and permit checks inside
controller are bounded and non-reentrant.

If lock acquisition times out, a deadline is missed, the controller
reports FAULT, or shutdown cannot complete, do not issue further normal
effort; signal independent root inhibit and record failure even if the
guard/queues are unusable. Faulted backend recovery is root-controlled:
first independently inhibit, quiesce all users, unbind view when safe and
recover/deinit according to :ref:`motor-interface-contract` and
:ref:`motor-driver-contract`. Restore dependencies and explicitly
reinitialize/rearm after approval; no automatic restart.

If periodic release overruns, do not perform burst catch-up control
iterations. Skip/rephase per the timing design; record the incident and
hold or fault according to approved deadline policy. The proposed default
for missed control deadline is fault and independent inhibit. Root-owned
watchdog must inhibit on missed heartbeat or task stall even if this task
cannot run. Coast, accepted zero and zero feedback are not equivalent
to physical standstill.

See :ref:`wheel-task-design` for detailed flow/timing and
:ref:`wheel-task-verification-plan` for planned verification.
