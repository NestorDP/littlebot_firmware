.. _speed-controller-verification-plan:

Speed Controller Verification Plan
==================================

:Revision: 0.1
:Status: Planned; not executed

Verify the pure PI model separately before controller integration. Use production controller C with mock MotorDriverOps, deterministic monotonic clock and root authorization service. CT uses the actual portable interface and suitable fake backend. IT requires approved board/resource configuration and independent protection.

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
   * - RV-SC-001
     - Architecture/storage review
     - Inspect dependency direction, one instance per wheel, no RTOS/vendor includes, heap/retained buffers or unbounded/blocking work; check caller serialization.
   * - RV-SC-002
     - Requirements and model review
     - Approve PI selection, units, finite bounds, timing/error policy, numerical tolerances and target characterization plan; review traces and unresolved limits.
   * - UT-SC-001
     - Initialization and lifecycle
     - Valid/invalid config, null pointers/output, duplicate Init, independent instances and borrowed view lifetime; no unexpected HAL lifecycle/actuation.
   * - UT-SC-002
     - Hold/reset/fault lifecycle
     - Disarmed, zero/invalid command, coast success/failure, reset conditions, latched fault cannot clear by Reset; no claim of standstill.
   * - UT-SC-003
     - Command/permit bounds
     - NaN/inf, out of range, stale or wrong generation; expire reference immediately before effort; denied authorization shall not dispatch nonzero; verify root escalation on operational invalidity.
   * - UT-SC-004
     - Feedback and clock
     - Mock timestamp captured immediately before Sample; coherent fields, measured/inferred source, timestamp regression, stale sample, invalid numeric/interval; outputs validity and original timestamp.
   * - UT-SC-005
     - NOT_READY and failures
     - Initial origin/early NOT_READY, later valid sample, data loss/feedback/IO status; never synthesize zero or stale valid data, coast on hold, no ordinary Stop on known fault, escalate.
   * - UT-SC-006
     - Independent PI oracle
     - Positive/negative tracking examples, first P-only cycle, variable valid delta_t, integral persistence and isolation, saturation and lower clamp. Compare C float output against approved reference tolerance.
   * - UT-SC-007
     - Numeric/anti-windup boundaries
     - Integral limits, upper/lower saturation and release, gain/overflow/nonfinite/zero dt; no opposite-sign braking, bounded effort and no new effort on numerical failure.
   * - UT-SC-008
     - Commit/Stop/status
     - Mock success and each rejected/fatal effort; verify candidate history committed only on success, coast status, failed Stop retains primary/cleanup errors and requests inhibit; explicit validity.
   * - UT-SC-009
     - Reversal and late authorization
     - Changed sign, root denial, hint-required/reversal-required/not-ready, explicit hint approval and fresh sample requirement, no implicit hint or same-cycle retries, authorization recheck immediately before actuation.
   * - CT-SC-001
     - Controller/Motor interface integration
     - Production controller and generic interface with deterministic MotorDriver backend; two distinct contexts, complete API/field mapping, one coherent sample and bounded output.
   * - CT-SC-002
     - Control authorization integration
     - Root permit and two wheel scenarios with timestamp expiry, coast, changed reference/hint, new feedback and rearm sequence; no effort without all conditions.
   * - CT-SC-003
     - Dependency failure/recovery
     - Inject faulted backend/errors and controlled root reinitialization; verify independent inhibit request, no unauthorized restart, outputs/peer unaffected.
   * - IT-SC-001
     - Closed-loop characterization
     - After board/protection approval, start with bounded safe tests; identify approved gains/interval/effort/reference limits; quantify tracking, overshoot, saturation, disturbance response, sign correctness. Thresholds approved before acceptance.
   * - IT-SC-002
     - Real timing and numerical execution
     - Measure actual acquisition interval/jitter, execution cost, timebase accuracy/latency and finite results under approved loads; compare with budget; no asserted target pass.

Acceptance
----------

Approve requirements and all applicable numerical/timing/protection
parameters; resolve implementation alignment findings; execute all applicable
host/component objectives and approved target scenarios; review actual
results, trace coverage and exclusions. Record any blocked physical
verification as pending rather than pass. No powered deployment approval
is provided by this documentation.
