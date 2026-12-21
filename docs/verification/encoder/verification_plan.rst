.. _encoder-verification-plan:

Encoder Driver Verification Plan
================================

:Revision: 0.1
:Status: Proposed; all objectives NOT RUN
:Target: TM4C123GH6PM / TivaWare
:Baseline: :ref:`encoder-driver-contract`, :ref:`encoder-requirements`

1. Purpose, environments and sequencing
---------------------------------------

Verify the refactored Encoder independently before adding it to Motor.
The DUT is the production Encoder source and header; host unit tests
substitute TivaWare and register access, component tests link real
production components, and IT tests use the target and controlled
stimulus. Neither existing Motor coverage nor source review constitutes
Encoder execution evidence.

.. list-table::
   :header-rows: 1

   * - Level
     - Environment / prerequisites
   * - RV
     - Workstation: pinned source, contract and requirement approval,
       hardware allocation review, compiler/static-analysis records.
   * - UT
     - GCC C11, Unity, TivaWare mocks, ASan/UBSan, gcovr; synthetic
       calibration values and edge/time vectors.
   * - CT
     - Workstation: real Encoder, real Motor/PWM where specified,
       mock peripheral access only; consumer harness distinct from
       future production Motor-Encoder integration.
   * - IT
     - TM4C123 hardware, approved electrical stimulus, calibrated
       instrumentation, independent actuation inhibit and gate closures.

Run RV first, UT after reviewed design/implementation, CT after UT and
Motor/PWM prerequisite regression, IT only after applicable HW
checks and safety approvals. IT-ENCODER-007 belongs to the future
Motor/controller integration milestone; it remains OPEN, not approved
for deferral, and is required for system acceptance. Q-only or C-only
cases are applicable to supported profiles selected by ED-02; document
N/A with approved rationale and test rejection of unsupported modes.

Candidate commands, to be implemented in Makefile (not available at
reviewed commit)::

   make test-encoder
   make test-encoder-component
   make coverage-encoder
   make test-motor
   make test-motor-pwm
   make test-pwm
   make test-serial
   make BUILD_TYPE=debug STRICT=1
   make format-check-file FILE=src/littlebot_hal/hardware_driver/encoder_tm4c123_tivaware.c
   make compile-db
   make tidy-file FILE=src/littlebot_hal/hardware_driver/encoder_tm4c123_tivaware.c

Record exact commands, compiler, SDK, mock revision, source commit and
coverage filter. Do not fabricate test count or logs. Proposed coverage
thresholds: 85% line and 85% branch for production Encoder and review
all uncovered high-risk paths. Use isolated/fresh coverage output, not
accumulated unrelated runs. Run target build before IT. A full firmware
build may expose unrelated legacy findings; disposition them explicitly.

2. Verification objectives
--------------------------

Each objective includes procedure, acceptance and objective evidence.
Requirement allocations are repeated in the bidirectional matrix.
Implement case-level suffixes (e.g. UT-ENCODER-001-01) when writing tests.
All objective statuses are currently NOT RUN. Evidence must be linked,
not merely described, for a future PASS.

Review and static verification
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

RV-ENCODER-001 - Review architecture and interface
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-ARCH-001, ENC-ARCH-002, ENC-LIFE-001, ENC-CFG-002, ENC-CON-001
:Status: NOT RUN

**Procedure:** Inspect declarations and call graph against Pattern A; compile a minimal public-header consumer with only the C standard library; review enums and pointer contracts.

**Acceptance:** No dependency leak, heap, ops table, actuation or ISR API; status/ownership rules match contract.

**Evidence:** Header compile log; review checklist and code locations.

RV-ENCODER-002 - Review hardware allocation and electrical inputs
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-CFG-001, ENC-CFG-004, ENC-OWN-002, ENC-INIT-002, ENC-INIT-003, ENC-INT-001
:Status: NOT RUN

**Procedure:** Compare side mapping with TI mux table, current Motor/PWM allocation and physical design; inspect PD7 commit, PF4/SW1, electrical limits, index alternatives and HW-01..08.

**Acceptance:** All conflicts dispositioned; physical details explicitly open until approved; no undocumented output drive.

**Evidence:** Signed pin allocation, schematic/continuity review, HW decision record.

RV-ENCODER-003 - Review configuration and arithmetic proof
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-CFG-002, ENC-CFG-003, ENC-MEAS-002, ENC-MEAS-003, ENC-MEAS-004, ENC-MEAS-006, ENC-CON-002
:Status: NOT RUN

**Procedure:** Review unsigned delta, half-range check, ceil bound, int64 range checks, cast order, finite conversion and timestamp assumptions using edge vectors.

**Acceptance:** No undefined signed overflow or implementation-defined out-of-range cast; explicit bounds and units; calibrated inputs required.

**Evidence:** Analysis worksheet, static diagnostics and boundary review.

RV-ENCODER-004 - Review lifecycle and fault paths
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-OWN-001, ENC-INIT-001, ENC-INIT-004, ENC-LIFE-001, ENC-LIFE-002, ENC-LIFE-003, ENC-DIAG-001
:Status: NOT RUN

**Procedure:** Inspect reservation/rollback flags, bounded waits, Deinit of partial configuration, raw error status and void API semantics; compare every return site to status table.

**Acceptance:** All partial paths have safe defined ownership and reachable recovery; no hardware access before ready.

**Evidence:** Lifecycle walkthrough, findings, strict compile log.

RV-ENCODER-005 - Review integration and observability
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-DIR-001, ENC-DIR-003, ENC-DIAG-002, ENC-CON-001, ENC-CON-002, ENC-INT-001
:Status: NOT RUN

**Procedure:** Inspect consumer contract, sign provenance, external inhibit/standstill policy, timestamp source, age and serialization; distinguish current vs future integration.

**Acceptance:** No fabricated measured sign or standstill, no feedback substitution; owners and future gates explicit.

**Evidence:** Review minutes, interface and safety policy references.

RV-ENCODER-006 - Review verification baseline and coverage
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-VER-001
:Status: NOT RUN

**Procedure:** Review requirements IDs, trace mappings, profile applicability, evidence formats and test code; inspect formatter, clang-tidy and strict-build output when implementation exists.

**Acceptance:** All requirements mapped; every selected test has acceptance criteria; uncovered critical paths addressed; no MISRA certification claim.

**Evidence:** Trace checker, analysis/coverage review and approved baseline.

Isolated host unit verification
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

UT-ENCODER-001 - Initialize each side in supported profile
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-CFG-001, ENC-CFG-003, ENC-OWN-001, ENC-INIT-001, ENC-INIT-002, ENC-INIT-003, ENC-INIT-004
:Status: NOT RUN

**Procedure:** Use mock readiness true; Init right then left with distinct configuration. Inspect call log, mux, QEI mode/max, no index reset, protected-bit sequence, optional latch order; mutate caller config.

**Acceptance:** Status OK; correct per-side hardware only; max UINT32_MAX; no active QEI timer/ISR; copied config unchanged; I0.

**Evidence:** Unity cases, mock call sequences and configuration snapshot.

UT-ENCODER-002 - Invalid arguments, unsupported profiles and precedence
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-CFG-002, ENC-LIFE-001, ENC-OWN-001, ENC-MEAS-004
:Status: NOT RUN

**Procedure:** Exercise null pointers, invalid sides/modes/hints, zero C/rate/limits, min>max, B(max) >= half range, unsupported profile; combine with initialized/faulted/busy conditions.

**Acceptance:** Exact INVALID_ARGUMENT, FAULTED, ALREADY_INITIALIZED, UNSUPPORTED or BUSY precedence; no mutation or calls on rejected inputs.

**Evidence:** Unity expected statuses and no-call assertions.

UT-ENCODER-003 - Resource ownership and lifecycle
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-OWN-001, ENC-LIFE-001, ENC-LIFE-003
:Status: NOT RUN

**Procedure:** Before init call Sample/Hint/Deinit; double Init; attempt same-side second instance, distinct-side Init, Deinit and reinit. Use copied instance to confirm owner identity (intentional negative test).

**Acceptance:** Non-owner operations do not touch hardware; expected status, successful release/reclaim; distinct side accepted.

**Evidence:** Unity lifecycle and ownership log.

UT-ENCODER-004 - Readiness timeout and partial-init recovery
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-INIT-001, ENC-LIFE-002, ENC-LIFE-003, ENC-DIAG-001
:Status: NOT RUN

**Procedure:** Inject not-ready for each distinct required peripheral, including last ready poll and never-ready; inspect no access to inaccessible resources. Recover via Deinit; simulate inaccessible cleanup where progress requires it.

**Acceptance:** At most 100000 polls per required resource; timeout IO and retained owner; FAULTED normal reads; correct partial cleanup, retention on failure and successful later recovery.

**Evidence:** Unity call counts, progress/fault/recovery logs.

UT-ENCODER-005 - First sample and early/repeated time
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-INIT-004, ENC-MEAS-001, ENC-MEAS-002, ENC-MEAS-007
:Status: NOT RUN

**Procedure:** Fill output with sentinels; first sample at arbitrary raw value and time; repeated timestamp and dt below min; then exactly min with changed counter.

**Acceptance:** First NOT_READY establishes origin, sentinel unchanged; early calls do not acquire or advance; subsequent sample references first origin.

**Evidence:** Unity snapshots and call-count checks.

UT-ENCODER-006 - Forward/reverse, zero and inversion
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-MEAS-003, ENC-MEAS-005, ENC-MEAS-006, ENC-DIR-001
:Status: NOT RUN

**Procedure:** For synthetic C=40, sample delta +5, -5, 0 at 100000 us and with invert_count; use both applicable modes and distinct sides.

**Acceptance:** Exact signed counts, cumulative position, time, zero velocity, tolerance on radians/rad/s; correct provenance.

**Evidence:** Unity double-reference comparison and snapshots.

UT-ENCODER-007 - Modulo rollover and half-range
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-MEAS-003, ENC-MEAS-004, ENC-LIFE-002, ENC-MEAS-007
:Status: NOT RUN

**Procedure:** Drive mock counter FFFFFFFD -> 00000002 and reverse; include endpoints 0/FFFFFFFF; inject half-range 0x80000000 with sentinel output.

**Acceptance:** Delta +5/-5 and +/-1 as applicable; ambiguous half-range returns DATA_LOSS, faults and preserves output.

**Evidence:** Unity hexadecimal vectors and sanitizer results.

UT-ENCODER-008 - Time limits and loss of continuity
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-MEAS-002, ENC-MEAS-007, ENC-LIFE-002, ENC-CON-002
:Status: NOT RUN

**Procedure:** Exercise min-1, min, max, max+1 microseconds, equal and regressed time, timestamps beyond uint32. Reinitialize after fault.

**Acceptance:** Exact boundary acceptance; regressed/excessive time faults, output untouched, new origin after Deinit/Init.

**Evidence:** Unity time vectors and state checks.

UT-ENCODER-009 - Rate bound and accumulator overflow
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-MEAS-004, ENC-CFG-002, ENC-MEAS-007
:Status: NOT RUN

**Procedure:** Use integer and fractional ceil B(dt), deltas at B and B+1 both signs, B(max) limit; accumulate near signed limits with a white-box private test fixture or isolated arithmetic helper (no public mutation API).

**Acceptance:** Boundary accepted, excess and overflow DATA_LOSS; no UBSan report; reject invalid configs without register access.

**Evidence:** Unity arithmetic vectors, fixture rationale, sanitizer log.

UT-ENCODER-010 - Numerical scaling and exact counts
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-CFG-003, ENC-MEAS-005, ENC-MEAS-006
:Status: NOT RUN

**Procedure:** Use several synthetic effective counts/rev (1, 40, 80 and large legal values), variable intervals, large cumulative signed count values, zero and negative samples.

**Acceptance:** Position_counts exact; finite float position/velocity within specified host tolerance; no division by zero or float-position subtraction.

**Evidence:** Unity comparison table and numeric error summary.

UT-ENCODER-011 - Direction hint and provenance
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-CFG-001, ENC-INIT-003, ENC-DIR-001, ENC-DIR-002, ENC-DIR-003
:Status: NOT RUN

**Procedure:** For supported C profile, test both configured forward levels and hints, repeat same hint and change under mock no-edge precondition; for Q reject valid hint. Invalid hints rejected. Inject direction-GPIO readiness loss.

**Acceptance:** Masked assigned GPIO write only for changed C hint, correct polarity and unchanged history; Q no output write; IO/fault on readiness loss; INFERRED vs MEASURED.

**Evidence:** Unity call log and sample quality assertion.

UT-ENCODER-012 - Runtime IO and detected QEI errors
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-DIAG-001, ENC-LIFE-002, ENC-MEAS-007
:Status: NOT RUN

**Procedure:** After I0 and I1, inject QEI not-ready and Q raw error before/after read (where Q supported), including competing owner attempt after fault, sentinels and Deinit recovery.

**Acceptance:** No access to inaccessible peripheral; IO/DATA_LOSS, no published sample, retained claim; no vendor fake-error claim.

**Evidence:** Unity mock call trace, status and recovery tests.

UT-ENCODER-013 - Deinitialization and side isolation
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-OWN-002, ENC-LIFE-003, ENC-INIT-002
:Status: NOT RUN

**Procedure:** Initialize both, interleave samples and allowed hint changes, Deinit one; preseed unrelated mock port bits. Simulate failed cleanup then retry.

**Acceptance:** Only owned QEI and optional direction pin affected, other sample history and shared clock/pins preserved; release only on success.

**Evidence:** Unity snapshots, ordered writes and cleanup logs.

UT-ENCODER-014 - Mock fidelity and coverage
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-VER-001, ENC-INIT-001, ENC-DIAG-001
:Status: NOT RUN

**Procedure:** Self-test reset, call logging, ready sequences, per-side register state, position wrap and raw error status; execute host suites with sanitizers and coverage filter.

**Acceptance:** Mock behavior matches documented subset; all tests pass; >=85% line and >=85% branch with critical omissions individually reviewed.

**Evidence:** Test report, sanitizer logs, gcovr HTML/JSON/summary.

Component integration verification
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

CT-ENCODER-001 - Production Encoder with real Motor/PWM coexistence
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-ARCH-002, ENC-OWN-002, ENC-CFG-001, ENC-CON-001
:Status: NOT RUN

**Procedure:** Link production Encoder, Motor and PWM with TivaWare mocks; root initializes each sequentially; interleave independent Encoder samples and existing Motor effort/Stop operations; compare GPIO and PWM unrelated bits.

**Acceptance:** No register or resource interference; no dependency on revised Motor API; unchanged Motor/PWM contract.

**Evidence:** Component test logs, per-port register diff; Motor/PWM regressions.

CT-ENCODER-002 - Production Encoder two-side composition
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-OWN-001, ENC-OWN-002, ENC-MEAS-005, ENC-CON-001
:Status: NOT RUN

**Procedure:** Compose both real Encoder instances using separate hardware substitute QEI counters; feed distinct asynchronous synthetic sequences and serialized calls; deinit left/reinit while right continues.

**Acceptance:** Exact independent histories and side isolation; no cross-writes; deterministic statuses.

**Evidence:** Host integration traces and independent expected vectors.

CT-ENCODER-003 - Error propagation to a sample consumer
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-MEAS-007, ENC-DIAG-002, ENC-CON-002, ENC-INT-001
:Status: NOT RUN

**Procedure:** Use a test harness as a future consumer (not a production Motor feature); call real Encoder, simulate first, early, normal, stale and faulted data; explicitly reject inferred sign when measured required.

**Acceptance:** Harness considers only OK and fresh quality-appropriate samples valid, never substitutes effort or zero on error; continuity reset indicated.

**Evidence:** Harness logs and consumer-policy test evidence; production integration later.

CT-ENCODER-004 - Legacy migration/build regression
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-ARCH-001, ENC-INIT-004, ENC-CON-001, ENC-VER-001
:Status: NOT RUN

**Procedure:** Inspect build source inventory for old driver coexistence, residual references and ISR registration; run new host suite, existing serial/PWM/Motor tests and strict target build when toolchain/SDK available.

**Acceptance:** No duplicate QEI owner or unresolved old calls; existing suites pass; target compilation and linkage succeed.

**Evidence:** Source inventory, command output, map file and regression summary.

Target integration verification
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

IT-ENCODER-001 - Board identity, electrical and pin readiness
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-CFG-001, ENC-CFG-004, ENC-INIT-002, ENC-INIT-003, ENC-INT-001
:Status: NOT RUN

**Procedure:** With motor power independently isolated, confirm board and sensor datasheets, continuity, GPIO mux, PD7 policy, safe PF4 isolation or remapping, levels/pulls and signal type. Use approved current-limited stimulus.

**Acceptance:** HW-01/02/03/06 closed; no contention, electrical limits met, correct QEI input mapping; no powered test until approved.

**Evidence:** Board revision/photograph, schematic/netlist, scope images and signed pin review.

IT-ENCODER-002 - Calibrate effective counts and polarity
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-CFG-003, ENC-CFG-004, ENC-DIR-001, ENC-DIR-002
:Status: NOT RUN

**Procedure:** Using safe fixture, measure raw count change and waveform over multiple known positive and negative wheel rotations each side; for C verify direction loopback and output levels without changing hint during edges.

**Acceptance:** Record reproducible counts/wheel rev and sign mapping; signed Q direction or C inferred label matches approved profile, no assumed 40.

**Evidence:** Calibration log, waveform capture, encoder model/gear data.

IT-ENCODER-003 - Position and angular velocity comparison
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-MEAS-003, ENC-MEAS-005, ENC-MEAS-006, ENC-DIR-001
:Status: NOT RUN

**Procedure:** Drive approved pulse/phase stimulus for known count/rate, zero and direction; compare timestamped samples with independent logic analyzer/reference; test within approved min/max intervals.

**Acceptance:** Counts exact for valid stimulus; radians/rad/s consistent with count/time reference plus documented physical/timing tolerance; no hidden filter or sign claim.

**Evidence:** Scope/logic analyzer trace, raw sample CSV and reference error calculations.

IT-ENCODER-004 - Rollover, error flags and reinitialization on target
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-MEAS-003, ENC-MEAS-004, ENC-LIFE-002, ENC-LIFE-003, ENC-DIAG-001
:Status: NOT RUN

**Procedure:** Use bench-only controlled register or signal fixture under motor inhibit to set counter near both wraps before origin; test sampled wraps, over-gap, Q invalid transition where supported, Deinit/reinit.

**Acceptance:** Correct +/- delta across wrap; detectable Q error/time fault inhibits valid samples until recovery; no assertion of detecting every corrupted edge.

**Evidence:** Target test image revision, UART capture, register and status trace.

IT-ENCODER-005 - Timing, rate, freshness and quantization
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-CFG-004, ENC-MEAS-002, ENC-MEAS-004, ENC-DIAG-002, ENC-CON-002
:Status: NOT RUN

**Procedure:** Measure timestamp-to-QEI-read delay/jitter, max gap, clock accuracy, QEI reliable rate across approved operating envelope and low-speed count step. Compare controller timing budget.

**Acceptance:** HW-05/HW-08 closed; approved conservative count/rate bounds, no half-wrap ambiguity within envelope, age and quantization acceptable to controller reviewer.

**Evidence:** Timing/edge-rate scope CSV, calculated limits, acceptance decision.

IT-ENCODER-006 - Dual-axis target isolation and lifecycle
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-OWN-001, ENC-OWN-002, ENC-LIFE-003, ENC-CON-001
:Status: NOT RUN

**Procedure:** With approved signal generators, run both QEI units at different rates; serialize calls; deinit/reinit one while observing other and Motor/PWM pin/clock state. No powered actuation required.

**Acceptance:** Both sides independent; no unintended port/clock changes or hidden ISR activity; release/reclaim behaves as specified.

**Evidence:** Dual-channel waveform and status records, GPIO/PWM readback.

IT-ENCODER-007 - Direction and system integration gate
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

:Requirements: ENC-DIR-003, ENC-DIAG-002, ENC-CON-001, ENC-CON-002, ENC-INT-001
:Status: NOT RUN

**Procedure:** After physical approval and revised Motor contract, verify independent inhibit, reversal policy, valid feedback before enable, coast/back-drive semantics and actual RTOS serialization/deadline under stress. For C explicitly demonstrate limitation in a safe fixture.

**Acceptance:** HW-07 closed, system accepts only qualified feedback; policy handles faults and inferred sign without treating Stop as physical standstill; no gate bypass.

**Evidence:** System-level verification record, safety-policy approval, RTOS traces. Future milestone, not waived.

3. Completion and change control
--------------------------------

* Review and approve ED-01..ED-09, profile and test applicability.
* Every mandatory requirement shall be mapped and necessary objectives
  PASS against a common approved revision. An approved N/A is not a PASS.
* Preserve raw evidence and reproducible commands. Failures require issue
  IDs, corrective change, rerun and traceability update. Do not reduce
  coverage or expected behavior solely to obtain passing results.
* Hardware/physical and system obligations remain open until recorded
  acceptance. No powered Motor experiments based solely on mocked tests.
* Any deferral requires an explicit maintainer decision, scope, risk,
  mitigation, owner and planned closure milestone. No deferral is
  pre-approved by this plan.
* Fill :ref:`encoder-verification-report` and approve separately.
