.. _speed-controller-design:

Speed Controller Design
=======================

:Revision: 0.1
:Status: Proposed architecture and source-reviewed migration
:Layer: Functionalities
:Contract: :ref:`speed-controller-contract`
:Requirements: :ref:`speed-controller-requirements`

Architecture
------------

The supplied architecture places one Speed Controller per wheel between
the Wheel Task and its Motor interface. The controller owns the local
control law and the use of the portable MotorDriver operations. It does
not own physical resources, a global PID object or a task.

.. code-block:: text

    Wheel Task (right/left, independent instances)
       | command, permit, time services
       v
    SpeedController (right/left)
       | sample -> compute -> authorized effort / coast
       v
    MotorDriver portable interface
       |
    Backend adapter -> Motor / PWM / GPIO / Encoder

One shared policy/clock service and serialization mechanism may be supplied
by the root, but each controller state and MotorDriver view is independent.
The implementation must not reach through the MotorDriver context.

Suggested code allocation (not verified existing files)::

    include/littlebot_functionalities/speed_controller.h
    src/littlebot_functionalities/speed_controller.c
    tests/unit/test_speed_controller.c

The legacy PID module may be replaced or wrapped after review; do not
expose its old semantics as a new MotorDriver contract. Choose Pattern A
caller-owned controller with direct typed functions. If another control
law is introduced, isolate numerical computation from IO and policy so
the same external boundary can be retained. An algorithm operations table
is optional future design, not a second mandatory hardware abstraction.

Logical state
-------------

.. list-table::
   :header-rows: 1

   * - Group
     - Responsibility
   * - Configuration
     - Borrowed MotorDriver; immutable gains/limits and time bounds; clock and authorization callbacks (root-supplied).
   * - Tracking
     - Integral term, previous accepted sample time/direction, last accepted effort validity; no shared mutable controller state.
   * - Control state
     - Uninitialized, hold/disarmed, tracking, reversal pending, fault; latched primary error and reason.
   * - Result
     - Coherent sample validity, input command identity, timestamps, effort validity and result category for task publication.

Operation flow
--------------

#. Under root's shared serialization, validate controller, command and
   arm generation. Obtain monotonic local time immediately before Sample.
   A disarmed/zero/stale command may still acquire telemetry if backend
   healthy, but cannot command nonzero effort.
#. Classify acquisition status and validate sample, interval and freshness.
   NOT_READY, stale observation, or unmet protection condition causes hold
   and coast rather than a stale nonzero effort. Fatal dependency failure
   requests root inhibit and faults without ordinary Stop on a known fault.
#. Handle zero command or unauthorized/reversal request before evaluating
   PI. For a changed direction, reset history, coast and request explicit
   root authorization. No implicit hint change.
#. Compute candidate PI state using the model in
   :ref:`speed-controller-mathematical-model`. Validate finite intermediates.
#. Immediately before actuation check monotonic command age, sample age,
   cycle deadline, root authorization and arm generation. If not permitted,
   coast and reset rather than issue nonzero effort.
#. Invoke one SetEffort (or Stop for zero). On OK commit candidate state
   and accepted effort; on ordinary reversal/hint/readiness rejection
   transition to hold and attempt one coast; on fatal failure latch fault,
   preserve primary error and request independent inhibit.
#. Return a complete diagnostic result. Wheel Task publishes queues only
   after releasing serialization. No logging, queue waits or scheduler
   calls inside the controller.

The root may explicitly authorize PrepareDirection after verified coast,
safe quiet inputs and sampling of the old interval. Under the same
serialization guard, delegate SetDirectionHint and discard old controller
history; no nonzero command until valid post-change sample and renewed
permission. Quadrature backends report measured direction and do not
require hints. A stale historical feedback flag is not sufficient;
the root must confirm freshness through each arm generation.

Timing and failure
------------------

The controller uses actual elapsed sample time, not a fixed assumed
150 ms task delay. Bound all calls and arithmetic; do not retry in a tight
loop. The clock and authorization services are bounded/nonblocking,
cannot reenter the Motor or task/controller, and are not a replacement
for independent physical protection. A stalled task or blocked lock may
prevent software Stop; a root-owned independent watchdog/inhibit path is
required before powered operation. See :ref:`wheel-task-design`.

Source review and migration
---------------------------

Source inspection on refactoring_oop_emulation found a legacy
``src/pid_controller.c`` and ``include/littlebot_firmware/pid_controller.h``.
They normalize error by max_speed, use local i/d/last_erro variables that
are reset each call (no persistent integral/derivative history), and
clamp output to [0, 1]. The constructor does not initialize max_speed;
it depends on a separate setter. The legacy wheel loop's controller and
actuation calls are commented out. These do not implement the new signed,
feedback-aware controller. Do not reuse commented gains or sample constant
as approved tuning. The proposed PI (Kd=0) provides a small deterministic
reference baseline with persistent history and anti-windup; selection
requires review, and PID or future TinyML may be evaluated later.

Verification
------------

Test the pure numerical function independently, then production controller
with fake MotorDriver, deterministic clock and permission provider. Check
call order, statuses, time bounds, saturation, resets, fault escalation,
no peer effects and independent state. Measure closed-loop performance
and WCET on target only within approved operating envelope. Planned
activities: :ref:`speed-controller-verification-plan`.
