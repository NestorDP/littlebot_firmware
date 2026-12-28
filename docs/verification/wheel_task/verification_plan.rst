.. _wheel-task-verification-plan:

Wheel Task Verification Plan
============================

:Revision: 0.1
:Status: Planned; not executed

Use deterministic host tests of the cycle helper without depending on FreeRTOS scheduling. Integration uses the production controller and portable MotorDriver over mock backends and mock/controlled IPC. Target RTOS tests measure timing, serialization and root protection. Do not run powered tests without approved protection and board configuration.

Use actual production code once implemented, deterministic fixtures and
independent reference calculations. Each objective asserts specific
observable results; collect source revision, environment, configuration,
test input, expected/actual result, status, evidence and exclusions.
Host mock results do not prove physical protection or target deadlines.
Quantitative tuning, protection and timing thresholds are approval gates,
not assumed project values. Record statement/branch coverage and justified
exclusions against the approved threshold. No coverage/pass is asserted.

.. list-table::
   :header-rows: 1
   :widths: 18 22 60

   * - Objective
     - Activity
     - Stimulus and acceptance criterion
   * - RV-WT-001
     - Architecture/resource review
     - Check side enum mappings, no raw HAL access or unbounded queue waits, one stable context per wheel and guard release on every path.
   * - RV-WT-002
     - IPC and timing review
     - Approve transport schema, paired-wheel coordination if needed, timeout/rearm, period/stack/priority/clock and response-time budget.
   * - RV-WT-003
     - Verification review
     - Check proposed requirements/objectives, host fixtures, source revision, target setup, approved acceptance limits and result/evidence reporting.
   * - UT-WT-001
     - Task creation identity
     - Inject distinct right/left parameters and controllers; duplicate/wrong side or queue handle, resource creation failure; no shared side pointer or accidental arm.
   * - UT-WT-002
     - Disarmed/startup
     - No command/no sample, fresh command with no permit, valid authorized command; verify controller called with correct metadata and no unauthorized nonzero.
   * - UT-WT-003
     - Command mailbox/freshness
     - Latest overwrite, unchanged local receipt time, duplicate/out-of-order/NaN/inf/expired/wrong generation; timeout triggers hold and new authorized command required.
   * - UT-WT-004
     - Schedule/overruns
     - Simulated absolute release, tick wrap/zero conversion, jitter and missed deadline, no burst catch-up, independent fault escalation and approved rephase only.
   * - UT-WT-005
     - Guard and lock failure
     - Mock bounded mutex timeout, recheck deadline after wait, ensure no actuation without guard; all paths release guard before queues/logs; independent fault notification.
   * - UT-WT-006
     - Reversal/hint orchestration
     - Fake controller requests direction hold, root denies/permits, explicit preparation, fresh post-change feedback and generation; no implicit or forced hint; no actuation during hold.
   * - UT-WT-007
     - Coherent telemetry and log saturation
     - Verify one status record per cycle with sample identity/position/velocity/validity, error and command metadata; overwrite or dropped logs never block; sticky fault remains visible.
   * - UT-WT-008
     - Failure/shutdown/rearm
     - Fatal controller, failed coast, stale heartbeat, shutdown request/ack timeout; inhibit, no ordinary control, no unsafe forced deletion, preserve resource lifetime and require root recovery.
   * - CT-WT-001
     - Two-wheel integration
     - Production helper/controller/portable interface with distinct mock backends and queues; verify per-side command/feedback routing, no cross-instance state, coherent status and safe startup.
   * - CT-WT-002
     - Timing, command and direction integration
     - Run command timeout/new command, sample readiness, late lock, reversal/hint changes and authorization; no stale actuation or automatic restart.
   * - CT-WT-003
     - Serial interoperability
     - Producer/consumer using approved schema and units; handle legacy protocol metadata differences; test paired-command generation/coherence if system requires atomic activation.
   * - IT-WT-001
     - Startup resource integration
     - On target with actuation independently inhibited test queue/task creation checks, correct side/calibrated dependency mapping and controlled startup rollback.
   * - IT-WT-002
     - Target RTOS response
     - Measure release period, jitter, lock wait, full response time/WCET, priority interference, stack/heap margins and missed release behavior across both wheels; compare with approved bounds.
   * - IT-WT-003
     - Contention and backpressure
     - Stress Serial/Logger and shared resource traffic, queue full and mutex contention; verify no unbounded block, correct guard behavior and timely status/fault escalation.
   * - IT-WT-004
     - Watchdog and controlled teardown
     - Approved fault injection under independent inhibit: missed heartbeat/stall, lock timeout, controller fatal failure and shutdown timeout. Verify independent protection and root recovery; record measured reaction bound and no unsafe forced resource release.

Acceptance
----------

Approve requirements and all applicable numerical/timing/protection
parameters; resolve implementation alignment findings; execute all applicable
host/component objectives and approved target scenarios; review actual
results, trace coverage and exclusions. Record any blocked physical
verification as pending rather than pass. No powered deployment approval
is provided by this documentation.
