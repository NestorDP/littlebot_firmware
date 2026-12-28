.. _wheel-task-requirements:

Wheel Task Requirements
=======================

:Revision: 0.1
:Status: Proposed; not approved or verified

These new WT requirements define the RTOS-side integration of the Speed Controller and Serial/Logger IPC. They are proposed and do not redefine MotorDriver or Speed Controller behavior. No exact task timing, protection policy, or IPC wire compatibility is assumed approved.
Each identifier is stable after review. The parent/related column in the
traceability matrix distinguishes portable-contract links and unresolved
upstream system requirements; it is not a claim of formal SRS allocation.
See :ref:`wheel-task-contract`,
:ref:`wheel-task-design` and
:ref:`wheel-task-traceability-matrix`.

.. _wt-arch-001:

WT-ARCH-001
-----------

The task shall use one common implementation with independently configured left and right contexts, explicit physical side mapping and corresponding Speed Controller; never infer side from a name or numeric cast between legacy and hardware enums.

.. _wt-arch-002:

WT-ARCH-002
-----------

The Wheel Task shall invoke the Speed Controller for normal operation and remain independent of direct MotorDriver, PWM, GPIO, Encoder and vendor-specific hardware operations; FreeRTOS scheduling and IPC shall stay in the task layer.

.. _wt-life-001:

WT-LIFE-001
-----------

The root shall validate all configuration, controller/view and distinct queue/guard/context prerequisites, create both tasks and resources with checked results while independently inhibited, and leave the system inhibited on partial startup failure.

.. _wt-life-002:

WT-LIFE-002
-----------

Tasks shall start disarmed and shall not allow nonzero effort before a fresh valid command, valid feedback and root authorization for their current arm generation.

.. _wt-cmd-001:

WT-CMD-001
----------

The Serial-to-Wheel boundary shall publish one per-side coherent latest command containing finite reference in rad/s, local receipt time, sequence/session and validity; task shall validate identity, range, time and ordering without refreshing producer time on read.

.. _wt-cmd-002:

WT-CMD-002
----------

The task shall use bounded nonblocking latest-value command intake and retain only the current valid command until approved timeout; duplicate, invalid, stale or out-of-order records shall not refresh authorization or generate new actuation.

.. _wt-cmd-003:

WT-CMD-003
----------

Command expiry or invalid stream shall cause hold/coast and invalidate authorization; a fresh new command and root rearm shall be required after timeout; queued old records shall not restart actuation.

.. _wt-time-001:

WT-TIME-001
-----------

Each task shall execute at most one periodic control transaction per nominal release using absolute phase, with nonzero representable configured period; actual sample time is supplied by monotonic microsecond clock and not by assumed task delay.

.. _wt-time-002:

WT-TIME-002
-----------

The root shall establish approved period, deadline, jitter/clock latency, age bounds, stack/priority and guard-wait budget consistent with Encoder and controller timing; measure each wheel under representative interference before powered acceptance.

.. _wt-time-003:

WT-TIME-003
-----------

On missed release/deadline or timing overrun the task shall not perform burst catch-up control. The proposed baseline shall fault, independently inhibit and require root recovery; a new release phase may be established only on approved rearm.

.. _wt-con-001:

WT-CON-001
----------

The root shall provide one bounded serialization discipline for complete operations on both wheel controllers and shared HAL resources and lifecycle; lock failure prevents controller actuation and triggers independent inhibit/escalation.

.. _wt-con-002:

WT-CON-002
----------

No queue wait, logging, serial I/O, task-wait or nested recovery shall occur while holding the shared guard; release it on every completed path before publication or waiting. No per-cycle heap allocation.

.. _wt-dir-001:

WT-DIR-001
----------

For reversal or required hint changes the task shall coordinate explicit root-approved protection, coast and fresh post-change feedback through the Speed Controller; no implicit hint change or nonzero effort during pending protection.

.. _wt-stat-001:

WT-STAT-001
-----------

A complete per-wheel latest status record shall contain coherent position/velocity from one acquired sample, sample timestamp/validity/provenance, command identity and accepted-effort validity plus relevant errors and task state; invalid feedback shall not be reported as new zero velocity.

.. _wt-stat-002:

WT-STAT-002
-----------

Status publication and diagnostic logging shall be bounded and nonblocking and occur outside the guard; saturation shall be recorded via counters and shall not suppress sticky fault indication or independent protection.

.. _wt-err-001:

WT-ERR-001
----------

On controller fatal fault, lock failure, missed deadline or stalled control heartbeat, the root shall independently inhibit physical actuation and coordinate fault recovery without relying on status, log or Serial Task availability; no automatic restart.

.. _wt-life-003:

WT-LIFE-003
-----------

Shutdown shall independently inhibit, prevent further normal effort, quiesce and acknowledge both wheel tasks within an approved bound, and release borrowed resources only after root-controlled controller teardown, view unbind and backend recovery/deinitialization; timeout shall never authorize unsafe forced deletion.

.. _wt-ipc-001:

WT-IPC-001
----------

Serial and Wheel IPC schema, local timebase, units and command generation shall be migrated together; any protocol that lacks validity/age metadata or needs paired-wheel atomic command activation shall have explicit approved compatibility or coordination policy before powered operation.

.. _wt-ver-001:

WT-VER-001
----------

Verification shall include deterministic cycle-helper host tests, controller integration and target RTOS timing/stack/IPC/watchdog/shutdown evidence with recorded revision, setup, thresholds and results.
