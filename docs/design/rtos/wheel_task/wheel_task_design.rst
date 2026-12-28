.. _wheel-task-design:

Wheel Task Design
=================

:Revision: 0.1
:Status: Proposed architecture and source-reviewed migration
:Layer: RTOS
:Contract: :ref:`wheel-task-contract`
:Requirements: :ref:`wheel-task-requirements`

Architectural context
---------------------

The supplied diagram shows a RIGHT and LEFT Wheel Task, the corresponding
Speed Controllers, per-side command and status queues and shared log_queue.
The Serial Task produces decoded commands and consumes status; each
Wheel Task invokes solely its Speed Controller. The root supplies shared
services, hardware lifetime and independently enforceable protection.

.. code-block:: text

    Serial Task
       |                         ^
       | cmd_vel_r / cmd_vel_l   | stat_r / stat_l (coherent records)
       v                         |
    RIGHT Wheel Task       LEFT Wheel Task
       |            shared             |
       |       log_queue -> Logger      |
       v                               v
    RIGHT SpeedController   LEFT SpeedController
       |                               |
    RIGHT MotorDriver        LEFT MotorDriver
       +--- root-managed shared serialization / hardware ---+

The task module may use FreeRTOS primitives. The controller and MotorDriver
are OS independent. No TivaWare, vendor clock register, Encoder or PWM
access in the Wheel Task; root injects the monotonic clock and authorization
services. Explicit typed side assignment prevents accidental swapped wheels.

Suggested code allocation (not existing declarations)::

    include/littlebot_firmware/task_wheel.h
    src/task_wheel.c
    tests/unit/test_wheel_task.c

Reuse the same task entry with separate long-lived contexts. A deterministic
one-cycle helper with injected command/clock/lock/controller/publish services
is recommended for host tests; FreeRTOS wrapper handles release, queue
creation and calls to that helper. Do not depend on a scheduler to test
control and fault policy.

Task and queue resources
------------------------

.. list-table::
   :header-rows: 1

   * - Resource
     - Proposed ownership
   * - WheelTaskContext (right / left)
     - Root-owned stable context containing side, own controller reference, own queue handles, immutable timing policy and local counters.
   * - cmd_vel_r, cmd_vel_l
     - Serial producer, respective Wheel consumer; single latest-value mailbox per side.
   * - stat_r, stat_l
     - Respective Wheel producer, Serial consumer; one complete latest-value record; two physical feedback quantities velocity/position.
   * - log_queue
     - Multiple producers (including wheels), Logger consumer; best effort and bounded.
   * - Shared HAL guard
     - Root-owned synchronization object (candidate priority-inheritance mutex); serializes both wheels, shared resources and root lifecycle.
   * - Independent protection/watchdog
     - Root/system owned; independent of telemetry, logger and stalled wheel; verifies heartbeat/deadline, authorizes or inhibits actuation.

The current RTOS configuration supports dynamic allocation and disables
static allocation. Initially create all queues, tasks and synchronization
objects at startup, check failure, and use no per-cycle heap allocation.
A migration to static RTOS objects requires explicit configuration changes.
Root must ensure borrowed queue/clock/controller lifetimes exceed task
lifetime and never delete objects in use.

Startup and shutdown
--------------------

#. Root establishes independent inhibit, validates calibrated board profiles,
   time service and protection policy; initializes shared PWM and Encoder
   dependencies and both Motors through their concrete APIs; bind portable
   views and initialize controller objects.
#. Create queues and guard, task contexts and tasks only with valid dependencies.
   Creation ordering may vary but no actuation permission before all startup
   checks succeed; on partial failure inhibit and unwind only owned resources.
#. Tasks initialize phase and command age tracking, enter disarmed hold.
   Root explicitly arms each permitted generation only after valid new
   command, feedback and protection conditions are met.
#. Shutdown: root inhibits first and signals both tasks; they stop issuing
   effort, finish the guarded transaction, request coast if permitted and
   acknowledge quiescence. Do not call ordinary Stop on a faulted backend.
#. Root checks acknowledgement (bounded timeout), coordinates all shared
   users, tears down controller state, unbinds views and performs controlled
   backend Deinit. Release dependencies only after successful release of
   owners. On failure retain owned storage and inhibit; no forced unsafe
   task deletion or automatic restart.

Periodic execution
------------------

.. code-block:: text

    wait for next absolute tick phase
           |
    record local time and inspect shutdown / health
           |
    read latest command without waiting; validate sequence/age
           |
    take shared guard with bounded wait
           |
    recheck command age, deadline, arm generation under guard
           |
    call SpeedController_Step (or explicit hold/coast/hint preparation)
           |
    release guard
           |
    publish coherent status and bounded diagnostic event
           |
    signal heartbeat / health; check deadline; wait or fault

The normal Step acquires its own fresh timestamp via root clock service
immediately before MotorDriver_Sample and checks age/authorization again
immediately before nonzero effort. When a disarmed/stale command is passed,
controller may sample for diagnostics if healthy but cannot actuate.
Use one controller transaction per release, not one transaction per queued
command. Do not hold a root-specific critical section across RTOS queue
operations or logging. The transaction includes shared dependency calls
and numerical update so the two wheels never interleave unsafe accesses.
Bounded lock wait is included in the cycle budget; timeout goes to the
independent inhibit/escalation path outside the guard. Never wait on other
task completion with the shared guard held.

Reversal/hint coordination
--------------------------

On a changed sign or REVERSAL_REQUIRED/DIRECTION_HINT_REQUIRED, ensure
coast is accepted where possible and invalidate permission. Root independently
enforces reversal protection (including approved quiet-input/old-interval
sampling policy and meaningful standstill conditions). For a backend with
inferred direction, when root approves a change, execute the controller's
explicit PrepareDirection operation under the same guard and require a valid
new sample afterward. For measured-direction quadrature do not issue a hint.
Keep feedback/command timestamps and generations coherent; no normal
effort in the same transaction as a pending hint change. A fresh command
that requests another direction is processed according to the root policy,
not a direct hardware switch. If policy cannot establish safe conditions,
remain inhibited. No automatic hint emulation or fixed delay inferred from
the legacy task.

Timing configuration and analysis
---------------------------------

The currently inspected source uses these values, which are historical
configuration, not approved values for the new task:

.. list-table::
   :header-rows: 1

   * - Parameter
     - Legacy source value / implication
   * - configTICK_RATE_HZ
     - 1000 (nominal 1 ms tick); sample timestamp still requires separate monotonic microsecond timebase.
   * - MOTOR_CONTROLLER_TASK_DELAY
     - 150 ms; commented control loop not evidence of suitable period.
   * - Legacy task stack depth
     - 128 stack elements; configMINIMAL_STACK_SIZE is 200, evaluate actual stack demand and allocation.
   * - Legacy priorities
     - Communication 1, left 2, right 3 relative to idle; current task creation actually uses left priority for both. Time slicing disabled; timer service priority 3.
   * - Queue config
     - VELOCITY_QUEUE_SIZE=5, VELOCITY_ITEM_SIZE=sizeof(float), separate velocity/position streams.
   * - Scheduler
     - Preemption enabled; static allocation disabled, dynamic allocation enabled.

The new configuration is intentionally not fixed until Encoder and control
timing are characterized:

.. list-table::
   :header-rows: 1

   * - Parameter
     - Approval/constraint
   * - T_w, D_w, J_w
     - Positive nominal period, completion deadline no greater than period, maximum release jitter; choose using encoder min/max accepted interval, measured duty/feedback response and schedulability.
   * - C_w, W_lock, interference
     - Characterize worst-case controller/HAL computation, bounded shared guard wait, higher-priority task/ISR interference and queue overhead.
   * - T_cmd_max, T_fb_max
     - Approved command-age and feedback-age cutoffs at actuation, consistent with the Encoder timing contract and system protection/watchdog.
   * - Clock precision and acquisition latency
     - Verify monotonic non-wrapping 64-bit microsecond service, actual accuracy and bounded delay from timestamp capture to sample.
   * - Priorities / stack / heap
     - Choose and verify after interference, mutex priority inheritance, both task response, stack high-water measurement and allocation checks. Do not inherit legacy priorities or stack depths blindly.
   * - Root watchdog/deadline
     - Independent inhibit on stalled/missed control cycles; timeout and worst-case reaction bound approved before powered tests.

A tick-based release period must be representable at the selected tick rate
and nonzero; define conversion/rounding explicitly. Actual feedback interval
may differ from release spacing due to jitter, serialized contention and
acquisition; demonstrate that valid acquisition stays in the Encoder's
approved interval/count-rate bounds. With a fixed-priority scheduler,
a necessary budget check for each wheel is C_w + W_lock + interference
+ release jitter <= D_w <= T_w (avoid double-counting overlapping
terms); verify worst-case response across both tasks and other load. This
simple inequality is not a proof of schedulability. Perform actual timing
analysis and measurement.

Use absolute periodic release instead of relative delay to prevent cumulative
phase drift. Handle tick wrap through the installed RTOS API; use monotonic
microsecond clock for validity windows and measured elapsed intervals.
If period is missed, do not issue bursts of catch-up steps. Proposed
deadline failure policy: mark fault, independently inhibit, quiesce and
require root recovery; rephase only after approved rearm. A healthy heartbeat
reflects completion/deadline and fault state, not just scheduler activity.

Source review and migration
---------------------------

The inspected branch contains ``src/task_motor_controller.c``,
``include/littlebot_firmware/task_motor_controller.h``, ``src/main.c``,
``src/task_communication.c`` and legacy queue definitions in
``include/littlebot_firmware/priorities.h``.

The legacy MotorControllerTaskInit receives a name and passes the same
side_left address and left priority for both calls from main. The right-side
creation path and wheel queue/control operations are commented out.
Moreover legacy MotorSide_t defines LEFT=0, RIGHT=1, whereas MotorTm4c123's
MotorSide uses RIGHT=0, LEFT=1. Never cast between these enums. Explicit
named mapping and validation are required. Task identity must not be
inferred from task name or a mutable global side. The legacy communication
task reads separate velocity/position queues and lacks the proposed
coherent timestamp/validity contract; migrate producer/consumer as one
compatible change. Existing IPC names and stack/period values do not
establish completed wheel task behavior.

Verification
------------

Verify cycle helper using mocks for queues, clock, controller and guard,
including empty/stale/invalid commands, left/right mapping, deadline/lock
failure, telemetry saturation and fault escalation. Host integration
uses a fake MotorDriver plus production controller when available.
Target RTOS integration measures timing response, mutex contention,
priority/stack, watchdog and controlled shutdown without assuming that
host verification proves physical protection. See
:ref:`wheel-task-verification-plan`.
