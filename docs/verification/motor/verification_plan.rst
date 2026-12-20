.. _motor-verification-plan:

Motor Driver Verification Plan
==============================

.. list-table:: Document identification
   :header-rows: 1
   :widths: 30 70

   * - Field
     - Value
   * - Project
     - Littlebot Firmware
   * - Component
     - Motor driver: ``motor_tm4c123_tivaware``
   * - Version
     - 0.1 (proposed)
   * - Status
     - Draft; pending baseline review and execution
   * - Target
     - TM4C123GH6PM / TivaWare / L298N
   * - Intended repository path
     - ``docs/verification/motor/verification_plan.rst``
   * - Verification baseline
     - Revised 40-objective Motor verification proposal; PWM Driver Contract
       v0.1 (proposed); Motor Driver Contract revision TBD

1. Purpose and scope
--------------------

This plan defines the objectives, procedures, acceptance criteria, environments
and evidence for verification of the Motor hardware driver. It covers caller-
owned Motor instances, shared PWM dependency usage, exclusive channel and
direction resources, signed command mapping, stopping, software reversal
rejection, lifecycle and error handling. Verification progresses from source
review to isolated unit testing, production-component integration and
standalone target testing.

The device under test is the production Motor backend, public declarations and
any production Motor dispatch code used by the backend. Component tests
additionally include the real PWM backend. Motor control laws, encoder
acquisition, velocity estimation, ROS 2, communication and full robot motion
are outside the present component scope. Physical reversal protection and
FreeRTOS serialization are retained as deferred system integration obligations.

2. Requirements baseline and applicability
------------------------------------------

The plan is not a replacement for the Motor Driver Contract. The 40 identifiers
and their objectives are retained from the revised proposal. The procedures and
criteria below are proposed verification specifications until reconciled with
the approved Motor contract, reviewed implementation and board configuration.
No test result, hardware observation or compliance certification is asserted.

.. list-table:: Authority and interpretation
   :header-rows: 1
   :widths: 30 70

   * - Source
     - Treatment
   * - User-approved planning scope
     - RV-MOTOR-001 through 007, UT-MOTOR-001 through 014, CT-MOTOR-001 through
       009, IT-MOTOR-001 through 010; IT-MOTOR-007 and IT-MOTOR-008 are
       deferred.
   * - PWM Driver Contract v0.1
     - Documented dependency behavior; the available revision is itself
       proposed, not a verified or approved hardware baseline. PWM requirement
       IDs refer to this revision.
   * - Motor Driver Contract
     - Not available for inspection when this plan was prepared. Replace
       provisional topic mappings with exact approved requirement IDs before
       execution for acceptance.
   * - Current Motor source / board wiring
     - Not available for inspection. Confirm public API, precise status values,
       pin mapping, electrical polarity and lifecycle behavior in baseline
       review.
   * - Proposed criteria
     - All Motor-specific behavioral assertions below are candidates, not newly
       imposed contract requirements. Differences require review and documented
       resolution; do not weaken an approved requirement to match
       implementation.

Each activity identifies its contract topic and, where relevant, documented PWM
requirement IDs. The labels P01 through P12 below identify open verification
decisions, not normative requirement identifiers. Exact Motor requirement IDs
shall be added to the separate traceability matrix only after the contract is
retrieved and approved. A test based on an unapproved expected value may be run
for characterization but cannot establish contractual compliance.

.. list-table:: Baseline decisions to resolve
   :header-rows: 1
   :widths: 25 75

   * - Decision
     - Required closure before affected acceptance tests
   * - P01 - Architecture/API
     - Confirm Pattern A, public type and operations, initialization
       preconditions, storage and dependency injection mechanism.
   * - P02 - Ownership
     - Specify exclusive direction GPIO and channel allocation, conflict
       status, ownership commit/release and which layer enforces conflicts.
   * - P03 - Validation
     - Approve valid input domain, null and configuration checks, deterministic
       error precedence, exact error/status mapping and side effects.
   * - P04 - Effort mapping
     - Confirm signed normalized command, duty conversion, polarity,
       zero/negative zero, tiny nonzero effort and PWM endpoint behavior.
   * - P05 - Direction and stop
     - Approve direction pin truth table (including stopped pin state), coast
       semantics, direct reversal response and permitted transitions.
   * - P06 - Faults and rollback
     - Approve readiness bound, supported dependency failures, state on partial
       failure, cleanup/retry and board-level inhibit/recovery.
   * - P07 - Hardware allocation
     - Confirm wiring, port/pin mux, GPIO lock or special-function
       restrictions, PWM channel assignment, board revision and L298N enable
       wiring.
   * - P08 - Ordering/timing
     - Approve gating and GPIO/configuration order, pulse limits, update
       deadlines and measurement decision rules. Separate electrical ordering
       from physical reversal safety.
   * - P09 - Lifecycle
     - Approve state-operation matrix, idempotence, teardown order, retry,
       shared PWM root responsibilities and return semantics.
   * - P10 - Physical reversal
     - Approve motor-specific conditions for safe reactivation, current limits,
       mechanical conditions and fault/abort policy.
   * - P11 - Concurrency
     - Approve serialization boundary for complete Motor operations and shared
       PWM access, task/ISR rules and shutdown protocol.
   * - P12 - Evidence and coverage
     - Approve applicable coding rules, static-analysis profile, coverage
       thresholds, justified exclusions and repeat counts.

3. Verification strategy
------------------------

.. list-table:: Verification methods
   :header-rows: 1
   :widths: 20 30 50

   * - Prefix
     - Method
     - Environment / dependency boundary
   * - RV-MOTOR
     - Review and static verification
     - Development workstation; contracts, code, target build and static-
       analysis results.
   * - UT-MOTOR
     - Unit testing
     - Host; production Motor with test-only PWM dependency and TivaWare
       substitutes.
   * - CT-MOTOR
     - Component integration testing
     - Host; production Motor and PWM together, with only TivaWare/register
       model substituted.
   * - IT-MOTOR
     - Target integration testing
     - TM4C123; production TivaWare and approved board setup, L298N and motors
       when permitted.

Each ID is a verification objective, not necessarily a single executable test.
Assign individual cases stable suffixes, for example UT-MOTOR-004-01, and link
each to its parent and requirement IDs. Review evidence and automated
assertions are complementary. A host register model cannot establish physical
waveform correctness, motor current, real-time guarantees or mechanical safety.

4. Verification environments and infrastructure
-----------------------------------------------

4.1 Development workstation
~~~~~~~~~~~~~~~~~~~~~~~~~~~

* Use the repository's configured C toolchain, strict compiler warnings, static
  analysis and formatting rules. Record compiler, analyzer versions and
  configurations, build flags, source commit and applicable coding-standard
  rules.
* Inspect production headers and sources, Motor and PWM contracts, architecture
  diagrams, board schematics, installed TivaWare source and device
  documentation. Compile the ARM target using the actual vendor dependencies.
* Record findings by file and line, rule, impact, decision and corrective
  action. Static analysis is not proof of complete MISRA compliance.

4.2 Host unit environment
~~~~~~~~~~~~~~~~~~~~~~~~~

* Use the existing Unity-based host framework and native compiler. Build the
  real Motor implementation against test-only substitutes with the public PWM
  API signature unchanged. If Pattern A uses direct calls, substitute link-time
  symbols rather than adding test-only virtual interfaces to production code.
* Provide a PWM double supporting per-channel command storage, logical enable
  state, lifecycle checks, configurable return values for supported failure
  modes, and a chronological operation log (operation, instance, channel,
  arguments, result, sequence). Model Disable as preserving stored duty in
  accordance with PWM-CH-004.
* Extend TivaWare GPIO mocks for ports D and E, plus any actual assigned ports.
  Model masked writes, direction configuration, readiness polling and
  preservation of unrelated pins. Use a shared event log covering both Motor-
  to-PWM calls and GPIO operations. Detect unexpected calls and invalid
  accesses.
* Start each case with known, zero-initialized instance storage and known
  peripheral model state. Release ownership through public API teardown, check
  its result, then reset doubles. Never silently reset a live private owner.
  Use isolated processes for unrecoverable-fault cases. Record seeded random
  inputs if used.
* Use sanitizers where supported (AddressSanitizer and
  UndefinedBehaviorSanitizer), plus gcov/gcovr or existing coverage tools in
  separate builds if needed. Do not count Unity, mocks or test harnesses in
  production coverage.

4.3 Host component integration environment
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

* Compile the production Motor and PWM modules and their production dispatch
  paths; do not link the PWM API mock. Verify selected link symbols or map
  file. Retain TivaWare GPIO/PWM/sysctl mock and address-validated simulated
  HWREG storage, preserving shared register read-modify-write semantics.
* Model clock readiness, period readback, endpoint register actions and channel
  gating consistently with installed TivaWare. Use a single ordered event log
  spanning all vendor calls and model register events that are observable.
* Construct one caller-owned PWM instance and two separate Motor instances.
  Initialize shared PWM only from the composition root; motors borrow the
  appropriate channel. Stop and deinitialize motors before root PWM
  deinitialization. Preserve fixtures on unsafe cleanup failures for diagnosis.
* Inject only failures that the production dependency can observe and report.
  Void-returning TivaWare calls cannot be made into imaginary status-returning
  calls. Illegal external deinitialization or reconfiguration is not a
  supported operational scenario; review the system guard rather than
  deliberately violate a live dependency contract.

4.4 Target environment
~~~~~~~~~~~~~~~~~~~~~~

Use the actual TM4C123 LaunchPad, production ARM build, TivaWare, approved
L298N board and standalone test firmware. Record board/model revisions,
firmware commit, clock configuration, pin map, supply configuration, test
program, instrument bandwidth, sampling rate, thresholds, probe arrangement,
calibration/uncertainty and any observed anomalies.

.. list-table:: Configuration baseline (confirm before execution)
   :header-rows: 1
   :widths: 35 65

   * - Parameter
     - Expected or candidate allocation
   * - PWM resource
     - PWM0 / PWM_GEN_1 (PWM Driver Contract v0.1)
   * - PWM outputs
     - PB4 / PWM_OUT_2 (left), PB5 / PWM_OUT_3 (right), documented PWM
       allocation; confirm wiring
   * - PWM mode / nominal command
     - Up/down, divider 1, nominal 25000 period ticks as described in PWM draft
   * - Clock / output polarity
     - 80 MHz nominal and active-high are proposed PWM-plan assumptions;
       measure/confirm actual settings
   * - Direction pins
     - Ports D/E are planned mock-extension targets; actual instance pin
       mapping and direction levels TBD under P05/P07
   * - Bridge enable and coast
     - Confirm active/inactive enable level, actual module jumper/wiring
       configuration and contract-defined direction state; do not infer from
       labels alone

* Stage A: motor power isolated and actuation prevented; verify electrical pin
  and timing behavior first. Use suitable instrumentation and approved
  wiring/probing procedure; no legacy driver may control the owned resources.
* Stage B: physical actuation only after electrical acceptance, approved
  power/current limits, guarding or secure fixture and a reviewed means to
  inhibit/disconnect the drive. Obtain project authorization for the powered
  setup. Stop and record any unintended actuation, unexpected waveform,
  overcurrent or unsafe behavior under the approved abort procedure.
* Do not perform energized rapid reversal or deliberate fault injection before
  physical protection is defined and approved. IT-MOTOR-006 may establish
  signal ordering with power isolated; it does not authorize immediate powered
  reversal.
* Use firmware step markers and simultaneous channel/enable/direction captures;
  do not use debugger halts as timing markers. Inconclusive measurement
  resolution means BLOCKED, not PASS.

4.5 Build and test organization
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Proposed Makefile targets (confirm actual naming): ``test-motor`` and
``coverage-motor`` for unit verification, and ``test-motor-integration`` for
component verification. The existing PWM and SerialPort suites remain
regression gates. Proposed standalone target test firmware is a separate build
using production sources, not the host doubles.

::

    tests/
      unit/                 Motor unit cases (PWM double linked)
      integration/          Motor + PWM production cases
      mocks/                PWM double, TivaWare and register model
      target/               Standalone target test application
    docs/verification/motor/
      index.rst
      verification_plan.rst
      traceability_matrix.rst
      verification_report.rst

The layout is illustrative; adapt to existing repository conventions. Verify
executable selection in CI, fail on any failed assertion or missing test, and
report unit and integration results separately.

5. Shared test conventions
--------------------------

5.1 Nominal behavior model (proposed)
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Use logical states U (uninitialized), S (initialized and stopped), F (forward)
and R (reverse). These are test model labels and need not correspond to
internal enumerations. Fault or indeterminate hardware state is not a normal
stopped state. The table is applicable only once P03, P04, P05, P06 and P09 are
approved. Exact return codes must come from the Motor contract.

.. list-table:: Nominal state transitions for a valid effort command
   :header-rows: 1
   :widths: 22 26 26 26

   * - Starting state
     - Zero
     - Positive
     - Negative
   * - U
     - Reject
     - Reject
     - Reject
   * - S
     - S; stopped
     - F; forward
     - R; reverse
   * - F
     - S; coast
     - F; update
     - Reject direct reversal
   * - R
     - S; coast
     - Reject direct reversal
     - R; update

Proposed signed effort e is finite in [-1, 1], and the requested PWM duty is
abs(e). The sign chooses the contract-defined direction. Both signed zeros
request stop. The physical duty follows the PWM quantization and enable
behavior, not a duplicate Motor quantizer. A tiny nonzero command may quantize
to zero; approve the corresponding logical Motor state in P04. A logical
stopped state or accepted zero command does not prove a stationary rotor.

5.2 Independent observations
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

* Check exact status, supported state/readback, ownership, dependency
  operations, relevant mock register fields, and unrelated channel/pin
  preservation. Compare against a pre-command snapshot for operations expected
  to have no effects.
* Check only contract-required event partial ordering (such as verified
  inactive enable before a direction transition), rather than freezing
  incidental internal function call counts. Require no unsafe intermediate
  output or invalid dependency sequence.
* For PWM integration derive expected compare/endpoint behavior independently
  from the approved PWM mode and input float representation. The documented PWM
  draft specifies nearest realizable duty, ties upward, with error at most half
  the adjacent spacing (PWM-DUTY-007). For the candidate even period P the PWM
  plan proposes spacing 2/P; confirm before use.
* Use both Motor roles and both directions; repeat asymmetric operations with
  roles interchanged. All state setup commands must succeed; compare failure
  effects with the recorded pre-state and approved failure policy.
* Use case-level logs for negative paths; do not infer physical inactivity from
  a successful void-returning operation or from logical enable state alone.

6. Review and static verification (RV)
--------------------------------------

RV-MOTOR-001 - Architectural compliance with Pattern A
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Motor interface, typed instance,
dependencies; P01/P09; PWM-GEN-001, PWM-OWN-003.

Preconditions: Architecture, contract, headers, production sources and target
build configuration available.

**Procedure**

1. Trace the Motor public API to the implementation, storage owner and PWM
   dependency; compare with the approved Pattern A design.
2. Inspect headers for vendor/RTOS dependencies, dynamic allocation and global
   mutable state; compile a minimal translation unit including the public
   header.
3. Trace conversion and direction responsibility; confirm PWM register
   operations remain in the PWM backend.

**Acceptance criteria**

* Architecture and interface agree with approved Pattern A; no prohibited
  dependency or duplicated PWM ownership/semantics.
* Any necessary deviations are reviewed, justified and reflected in the
  contract.

Evidence: Annotated architecture, header-compile command/log, file-and-line
review checklist.

RV-MOTOR-002 - Resource ownership, lifecycle and concurrency
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Exclusive and shared resources;
P02/P09/P11; PWM-OWN-001 through PWM-OWN-005, PWM-CON-001 through PWM-CON-005.

Preconditions: Resource map, lifecycle model, composition root and concurrency
policy (or documented open policy).

**Procedure**

1. Trace ownership for direction pins, channels, shared generator, GPIO clocks
   and instance storage from allocation to release.
2. Review duplicate initialization, aliasing, partial initialization, teardown,
   ownership release and calls from tasks/ISRs.
3. Identify serialization scope for complete Motor commands and shared PWM
   operations; review root sequencing and deferred IT-MOTOR-008.

**Acceptance criteria**

* No overlapping exclusive assignment is permitted by the approved ownership
  layer; Motor cannot deinitialize shared PWM.
* Lifecycle review identifies every unsafe failure/recovery path and
  concurrency obligation. Unresolved mandatory policies block affected
  acceptance.

Evidence: Resource ownership matrix, lifecycle and concurrency review, open-
decision/defect records.

RV-MOTOR-003 - Coding standard compliance and static analysis
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Implementation quality; P01/P12.

Preconditions: Production sources, approved rules, warnings and analyzer
configuration.

**Procedure**

1. Build host and ARM code with project warning profile; run configured static
   analysis and formatting checks.
2. Inspect findings involving nulls, enum bounds, initialization, casts, float
   checks, signed/unsigned arithmetic and ownership.
3. Classify every diagnostic and link fixes or approved deviations; rerun
   checks.

**Acceptance criteria**

* Target compilation succeeds; no unresolved unacceptable diagnostic or
  unreviewed deviation.
* Applicable coding rules are checked with documented evidence; no
  unsubstantiated MISRA certification.

Evidence: Compiler and analyzer logs, configuration, reviewed deviations and
retest artifacts.

RV-MOTOR-004 - TM4C123 and L298N hardware configuration
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Pin allocation, peripheral timing and
bridge state; P04/P05/P07/P08; PWM-CFG-001 through PWM-CFG-003, PWM-CH-005.

Preconditions: Approved schematic/wiring, actual module and installed
vendor/device references.

**Procedure**

1. Cross-check PWM pins/channel mapping, direction port/pin masks, GPIO mux and
   peripheral readiness against device documentation.
2. Review L298N enable and direction truth table against actual module wiring
   and reset/inhibit behavior; check for conflicting alternate functions or
   pins requiring special configuration.
3. Confirm allowed clock, PWM frequency, duty endpoint implementation and GPIO
   configuration; prepare approved instrument/abort setup.

**Acceptance criteria**

* Pin map and logical-to-electrical truth table are approved; no unresolved
  resource or setup incompatibility.
* Startup/reset assumptions and hardware limitations are documented and
  allocated to target verification.

Evidence: Reviewed schematic/pin table, documentation revisions, configuration
checklist and hardware risk record.

RV-MOTOR-005 - Error handling, stopping and reversal protection
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Safe output sequencing and failure
semantics; P03/P05/P06/P08/P10.

Preconditions: Contract, control flow and approved fault policy or explicit
open decisions.

**Procedure**

1. Walk nominal and error paths for Init, effort, Stop and Deinit, including
   each fallible operation.
2. Review finite readiness, output gating, state commit, rollback, shared
   resource preservation and direct reversal handling.
3. Separate logical stop and direct reversal rejection from physical rotor
   protection; identify inhibited recovery and target restrictions.

**Acceptance criteria**

* Every detectable error has documented status, observable state and recovery
  policy; no false success or unauthorized re-enable.
* Safety-critical ordering and physical protection obligations are traceable;
  unresolved protection blocks energized affected tests.

Evidence: Control-flow review, failure-mode table, defects and risk decisions.

RV-MOTOR-006 - Requirements and contract traceability
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: All applicable Motor requirements and
dependency obligations; P01-P12.

Preconditions: Current Motor/PWM contracts and system requirements available.

**Procedure**

1. Enumerate normative requirement IDs with revision and applicability; map
   them to one or more verification objectives and case IDs.
2. Review reverse mapping for every objective; flag gaps, ambiguous
   requirements, characterization-only cases and deferred obligations.
3. Review coverage of each requirement with appropriate environment and
   evidence; obtain approval for gaps or baseline changes.

**Acceptance criteria**

* 100% of applicable requirements have traceable verification or explicitly
  reviewed deferred obligations.
* No invented requirement IDs or unsupported compliance claims; unresolved
  requirements are not marked verified.

Evidence: Reviewed traceability matrix and baseline decision register.

RV-MOTOR-007 - Dependency contracts and interface compliance
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Borrowed PWM API use;
P01/P02/P03/P06/P09; PWM-OWN-003, PWM-DUTY-001 through PWM-DUTY-005, PWM-CH-001
through PWM-CH-005, PWM-ERR-001/002.

Preconditions: PWM and Motor APIs with approved revisions and dependency
contract.

**Procedure**

1. Compare each Motor-to-PWM call, argument, channel, expected status and
   precondition with the PWM API.
2. Check that composition root owns PWM Init/Deinit, Motor does not manipulate
   PWM registers directly, and channel disable does not assume stored duty is
   cleared.
3. Review supported failures and future recovery obligations; distinguish
   observable status errors from unobservable electrical faults.

**Acceptance criteria**

* Calls and result handling satisfy approved dependency contract; no shared
  lifecycle violation or invalid argument conversion.
* Any proposed new dependency capability is approved before being used as an
  acceptance criterion.

Evidence: Dependency call matrix, source review and approved status mapping.

7. Host unit verification (UT)
------------------------------

UT-MOTOR-001 - Initialization and ownership
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Initialization, exclusive resources,
borrowed PWM; P01/P02/P05/P09.

Preconditions: Fresh Motor(s), initialized PWM double, valid configurations and
empty operation log.

**Procedure**

1. Initialize each instance in both orders; inspect copied/retained
   configuration as specified, logical stopped state and resource claim.
2. Repeat Init on an active instance; attempt a second owner for an exclusive
   allocation as defined by P02.
3. Deinitialize successfully and reinitialize using the released allocation.

**Acceptance criteria**

* Valid Init enters initialized/stopped state and leaves the selected bridge
  enable inactive; unrelated resources unchanged.
* Duplicate and conflicting calls return documented errors without disturbing
  existing ownership; released resources are reusable.
* Motor never invokes shared PWM Init/Deinit.

Evidence: Unity assertions, PWM/GPIO event log and ownership snapshots.

UT-MOTOR-002 - Argument validation and error precedence
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Public argument domain and status order;
P01/P02/P03.

Preconditions: Valid and uninitialized Motor fixtures; approved
operation/status matrix.

**Procedure**

1. Test each applicable operation with null instance, null
   config/dependency/output, invalid channel/side/pin configuration or other
   representable invalid values.
2. Combine invalid argument and invalid lifecycle/ownership state to
   distinguish precedence; seed output variables with sentinels.
3. Compare relevant pre/post state and call history for rejected inputs.

**Acceptance criteria**

* Exact approved status and precedence for each case; invalid inputs do not
  index invalid resources or alter outputs, ownership or state.
* Output storage is written only when the contract permits; arbitrary invalid
  non-null pointers are excluded.

Evidence: Case/status matrix, event logs, snapshots and sanitizer results.

UT-MOTOR-003 - Peripheral readiness and PWM dependency failures
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Finite waits and dependency status
mapping; P03/P06/P09.

Preconditions: GPIO readiness controlled; PWM double configured for contract-
permitted failures.

**Procedure**

1. Inject not-ready timeout for each used GPIO peripheral separately; also test
   readiness before the bound.
2. Inject each supported PWM failure at its observable call site, including
   dependency not initialized where explicitly supported.
3. Verify status, bounded poll count, no unauthorized actuation, and approved
   recovery/retry after restoring prerequisites.

**Acceptance criteria**

* No indefinite waits; error maps to documented Motor status; failed operations
  do not falsely commit success.
* Other Motor resources are unchanged; continued operation occurs only when
  approved recovery is established.

Evidence: Readiness counters, per-failure injection configuration, status and
event logs.

UT-MOTOR-004 - Signed effort and duty-cycle mapping
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Effort semantics; P04/P05; PWM-DUTY-001,
PWM-DUTY-004.

Preconditions: Initialized/stopped Motor, PWM double, approved direction table.

**Procedure**

1. For each side and independently from stopped state apply -1, -0.75, -0.5,
   -0.25, 0, 0.25, 0.5, 0.75, 1; stop between opposite signs.
2. Inspect PWM requested duty, selected channel, enable state and direction;
   repeat same-sign magnitude changes.
3. Compare requested duty to independent abs(e) oracle, not the production
   conversion.

**Acceptance criteria**

* For accepted nonzero commands, selected direction and requested duty equal
  approved mapping; zero requests coast.
* No second Motor channel or unrelated pins change.

Evidence: Input/expected/actual table, PWM call history and state assertions.

UT-MOTOR-005 - Direction GPIO configuration
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Direction truth table and pin masking;
P05/P07.

Preconditions: Approved configured pin map, seeded unrelated GPIO state.

**Procedure**

1. Initialize each Motor; inspect output directions and initial pin levels.
2. Run forward, stop and reverse from stopped; inspect only selected masks and
   output values.
3. Seed unrelated pin directions/data and verify preservation across both
   roles.

**Acceptance criteria**

* Only assigned pins are configured/written and levels agree with approved
  direction and stop truth table.
* No unintended alternate function or unrelated bit changes in the mock.

Evidence: GPIO configuration/writes, before/after port snapshots.

UT-MOTOR-006 - Direct reversal rejection
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Software direction transition policy;
P03/P05/P06.

Preconditions: Motor running under a known accepted positive or negative
command.

**Procedure**

1. Clear event history; request opposite sign without stopping; repeat from the
   other direction and for both Motors.
2. Inspect status, direction writes, enable/duty changes and resulting logical
   state.
3. Apply supported follow-up command after rejection, including stop.

**Acceptance criteria**

* Opposite-sign direct command is rejected with approved status; no reverse
  actuation is enabled.
* State and outputs follow approved rejection policy (unchanged or explicit
  protective stop); other Motor unaffected.

Evidence: Pre/post state, ordered event logs and exact statuses.

UT-MOTOR-007 - Coast stopping behavior
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Zero effort and Stop semantics;
P05/P08/P09; PWM-CH-004/005.

Preconditions: Motor initialized and actuating in each direction.

**Procedure**

1. Apply zero effort and explicit Stop if defined by the API; inspect gating,
   duty storage and pin state.
2. Repeat stopping while already stopped; inspect idempotence and effect on the
   other Motor.
3. Confirm direction changes, if specified on stop, occur after gating.

**Acceptance criteria**

* Selected output becomes logically inactive; stop pin and stored command
  behavior match approved contract.
* No braking behavior is substituted for coast; no other Motor or shared
  generator operation.

Evidence: PWM/GPIO sequence, stopped state and repeated-call status.

UT-MOTOR-008 - Motor independence and resource preservation
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Channel and direction isolation; P02/P07;
PWM-DUTY-003, PWM-CH-002.

Preconditions: Two initialized motors; seeded unrelated pin and PWM state.

**Procedure**

1. Apply distinct same-direction efforts to both; update/stop/restart one while
   inspecting the other.
2. Repeat with roles swapped; snapshot untouched GPIO bits and PWM
   command/enable state.
3. Verify no unintended root lifecycle calls or shared configuration changes.

**Acceptance criteria**

* Operations affect only allocated channel/pins and preserve other commands and
  unrelated resources.
* Mock traces contain no root Init/Deinit or shared-period change from Motor
  code.

Evidence: Before/after snapshots, per-channel logs, assertion results.

UT-MOTOR-009 - Lifecycle, shutdown failures and ownership release
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Teardown/error handling; P02/P06/P09;
PWM-OWN-003.

Preconditions: Both initialized Motors, approved shutdown policy and injectable
supported failure sites.

**Procedure**

1. Exercise allowed Init/Stop/Deinit sequences and calls before Init or after
   successful Deinit.
2. Inject each supported shutdown failure; inspect status, gating attempts,
   state and retained/released ownership.
3. Restore safe conditions using approved policy; retry and initialize a new
   Motor on released resources.

**Acceptance criteria**

* Successful shutdown establishes inactive selected output, releases only owned
  resources and permits reuse.
* A shutdown failure is not reported as success; no premature release of
  potentially active resources; peer and shared PWM preserved.

Evidence: Lifecycle matrix, failure/retry logs and ownership observations.

UT-MOTOR-010 - PWM and GPIO operation ordering
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Output gating and directional
transitions; P05/P06/P08.

Preconditions: Shared chronological PWM/GPIO event log; approved partial order.

**Procedure**

1. Capture Init, start, same-sign update, stop, stopped-to-other-sign start and
   Deinit.
2. Verify gating before direction changes, configuration before re-enable, and
   specified state commit after successful operations.
3. Repeat with supported failures immediately before/after each observable
   boundary.

**Acceptance criteria**

* Required event order holds; no forbidden enable or direction write after
  failed prerequisite.
* No unintended side effects or sequencing that contradicts approved
  stop/reversal policy.

Evidence: Ordered event traces with partial-order assertions, including failure
paths.

UT-MOTOR-011 - Numerical boundary and exceptional input values
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Finite domain, endpoints, quantization
delegation; P03/P04; PWM-DUTY-001/002.

Preconditions: Approved signed effort type/domain; valid fixture.

**Procedure**

1. Exercise signed zeros, exact endpoints, adjacent representable values
   inside/outside bounds (e.g. nextafterf), very small finite magnitudes, NaN
   and both infinities if float.
2. Test invalid input from stopped and active states and record pre/post state.
3. For valid tiny positive/negative values compare forwarded magnitude and
   agreed logical state; leave realization to PWM.

**Acceptance criteria**

* All approved domain values map correctly; nonfinite and out-of-range inputs
  reject with correct status and no mutation.
* Endpoint and near-zero behavior follow approved policy without Motor-side
  quantizer or unsafe reversal bypass.

Evidence: Boundary vector table including exact float representations,
assertion and sanitizer logs.

UT-MOTOR-012 - Internal state consistency and failure recovery
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Failure atomicity/indeterminate state;
P03/P06/P09.

Preconditions: Approved fault-state/postcondition matrix and valid fixture.

**Procedure**

1. Inject supported failures during command, stop and enable transitions; vary
   prior state and completed operations.
2. Compare observable state with successfully completed actions and failure
   policy.
3. Attempt only permitted follow-up operations; recover through defined
   inhibit/retry/reset path.

**Acceptance criteria**

* No success is reported for failed operations; no claim of stopped hardware
  when not established.
* State and ownership remain consistent with documented fault/recovery
  behavior; no unauthorized reactivation.

Evidence: Fault scenario matrix, per-step event logs and recovery results.

UT-MOTOR-013 - Initialization failure rollback
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Acquisition rollback and retry;
P02/P06/P09.

Preconditions: Known uninitialized Motor storage; working peer; supported
failure injection.

**Procedure**

1. Enumerate distinct fallible Init steps; inject failure at each and record
   acquired resources and actions.
2. Check rollback of completed steps and peer preservation; test competing
   acquisition only when allowed.
3. Restore prerequisites; retry Init if safe or retain fault for approved
   recovery.

**Acceptance criteria**

* No partial success or leaked claim when safe cleanup is possible; otherwise
  retain required ownership/inhibit and report failure.
* Existing initialized peer remains unaffected; successful safe retry produces
  normal stopped state.

Evidence: Failure step matrix, acquisition/rollback log and retry results.

UT-MOTOR-014 - Repeated commands and state transitions
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: State model and idempotence;
P03/P04/P05/P09.

Preconditions: Approved state-operation matrix and reset fixture.

**Procedure**

1. Execute every valid/invalid edge in the state matrix, both signs and both
   roles.
2. Run repeated identical commands, same-sign updates, repeated zeros and
   stop/restart sequences under approved preconditions.
3. Run finite deterministic command sequences with a reference state model;
   verify result after each step.

**Acceptance criteria**

* Every transition matches approved status and next state; repeated commands
  preserve required invariants.
* Direct reversal remains rejected and no extra unsafe re-enable or resource
  leak appears.

Evidence: State/edge coverage table, deterministic sequences and logs.

8. Host component integration verification (CT)
-----------------------------------------------

CT-MOTOR-001 - Initialization of two motors using one shared PWM instance
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Composition root and channel ownership;
P01/P02/P09; PWM-INIT-001/002, PWM-OWN-003.

Preconditions: Production Motor/PWM linked; valid shared PWM period and two
distinct Motor allocations.

**Procedure**

1. Initialize PWM from root once, then left and right Motors; repeat in
   opposite order on fresh fixture.
2. Inspect generator/clock initialization counts, output enables and each
   instance state.
3. Inspect peer state after second Init, then cleanly stop/deinitialize both
   before root shutdown.

**Acceptance criteria**

* One root PWM lifecycle, both motors initialized with inactive owned outputs,
  two independent channel claims.
* Second Motor initialization does not reconfigure or reset the shared
  generator or the first channel.

Evidence: Link map, initialization trace, register snapshots and test log.

CT-MOTOR-002 - Effort mapping through the real PWM implementation
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: End-to-end duty and direction;
P04/P05/P07; PWM-DUTY-003/006/007.

Preconditions: Both Motor/PWM modules initialized; verified period model and
independent quantization oracle.

**Procedure**

1. From stopped apply representative positive and negative commands and
   endpoints, one side at a time.
2. Read stored PWM command where supported and compare generator
   actions/compare values and direction register fields to oracle.
3. Stop between opposite commands; repeat for both channels and compare with
   independent expected values.

**Acceptance criteria**

* Stored and realized modeled configuration matches signed effort mapping and
  real PWM quantization policy.
* Only owned output and direction fields change; no physical waveform claim
  made.

Evidence: Input/output oracle table, register evidence, production test log.

CT-MOTOR-003 - Independent actuation of both motors
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Shared generator and channel isolation;
P02/P07; PWM-DUTY-003, PWM-CH-001/002.

Preconditions: Two active Motor instances on distinct channels.

**Procedure**

1. Apply unequal nonzero efforts to both motors, including opposite logical
   directions.
2. Update magnitude of one; inspect peer channel command, enable,
   compare/action fields and direction bits.
3. Swap roles; include endpoint updates and preserve unrelated seeded register
   fields.

**Acceptance criteria**

* Peer state, configured waveform parameters and unrelated resources remain
  unchanged.
* Shared period and generator state are not altered by per-motor updates.

Evidence: Paired before/after register snapshots, output command matrix and
event traces.

CT-MOTOR-004 - Stopping and restarting individual motors
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Stop/restart and stored command
semantics; P05/P08; PWM-CH-003/004/005.

Preconditions: Two active channels with different accepted duties.

**Procedure**

1. Stop one Motor; inspect output gating, direction and stored duty according
   to both contracts.
2. Update/restart stopped Motor with an approved new effort; verify no stale
   duty is enabled.
3. Try repeated stop and direct reversal while active; repeat with roles
   exchanged.

**Acceptance criteria**

* Selected stop/restart follows contract, with no stale command enabled and no
  direct reverse actuation.
* Peer output remains logically enabled with unchanged configuration; generator
  continues operating.

Evidence: Gating/action register records, event log and statuses.

CT-MOTOR-005 - Shared PWM lifecycle and resource preservation
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Root lifecycle; P02/P09; PWM-OWN-003/004,
PWM-DEINIT-001 through PWM-DEINIT-004.

Preconditions: Both Motors initialized with shared PWM, at least one active.

**Procedure**

1. Stop/deinitialize one Motor while peer is active; compare generator and peer
   state.
2. Reinitialize released allocation if allowed; stop/deinitialize both, then
   perform root PWM Deinit.
3. Verify root and Motor ownership reusable after complete teardown; inspect
   unrelated register preservation.

**Acceptance criteria**

* Per-motor lifecycle never shuts down shared generator or peer channel; only
  root shuts down after users quiesce.
* Successful teardown releases appropriate ownership, disables outputs and
  preserves unrelated resources.

Evidence: Root/Motor call history, resource snapshots and reuse test results.

CT-MOTOR-006 - Dependency failure propagation and recovery
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Observable production dependency
failures; P03/P06/P09; PWM-INIT-003/004, PWM-ERR-001/002.

Preconditions: Production PWM present, real detectable failure points
identified, approved recovery procedure.

**Procedure**

1. Inject a root PWM initialization failure using readiness/readback model;
   verify composition root prevents Motor activation until successful retry.
2. Exercise Motor initialization with dependency unavailable if the approved
   Motor API supports that rejection; inject GPIO readiness failure with
   already working shared PWM.
3. Exercise any other production-reachable PWM status failures identified by
   review and restore prerequisites; do not invent error returns for void
   functions.

**Acceptance criteria**

* Exact applicable Motor/root statuses, no unsafe activation, no lost peer
  resources; safe retry only after documented recovery.
* Unsupported failure paths are documented as not applicable to CT with
  rationale and checked in RV/UT where relevant.

Evidence: Production failure reachability matrix, mock fault configuration and
recovery logs.

CT-MOTOR-007 - End-to-end PWM and GPIO operation ordering
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Cross-component signal configuration
order; P05/P08; PWM-CH-004/005.

Preconditions: Unified vendor/event/register log, approved partial order and
known register states.

**Procedure**

1. Capture Init, start, same-direction update, stop, stopped direction change
   and Deinit.
2. Trace Motor calls into actual PWM backend gating and endpoint actions plus
   GPIO writes; compare observed ordering.
3. Repeat under observable error paths; identify unmodeled synchronization
   effects for IT-MOTOR-006.

**Acceptance criteria**

* Modeled output is inactive before direction changes where required, intended
  duty configured before enabling, and no peer disruption.
* No unsafe reactivation after failed prerequisite; physical timing remains
  unverified until target measurements.

Evidence: Unified sequence log, register/event timeline and partial-order
assertions.

CT-MOTOR-008 - Conflicting resource allocation
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Exclusive resource claims; P02/P07/P09;
PWM-OWN-001/002/003.

Preconditions: Approved conflict enforcement layer included in test or
documented for review; one owner active.

**Procedure**

1. Attempt a duplicate channel allocation and overlapping direction mask
   through the responsible allocation layer, separately and in each allocation
   order.
2. Attempt distinct channels and nonoverlapping pins; verify legitimate shared
   PWM usage.
3. Release legitimate ownership and retry earlier conflicting allocation where
   now valid.

**Acceptance criteria**

* Conflicts rejected at documented layer without modification of existing
  owner; valid nonoverlapping configuration accepted.
* If allocation is fixed by construction, verify prohibited configurations
  cannot be constructed and record static proof rather than inventing runtime
  rejection.

Evidence: Allocation/error matrix, ownership snapshots, relevant design/build
evidence.

CT-MOTOR-009 - PWM quantization and boundary behavior
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Production quantization; P04/P07; PWM-
CFG-002, PWM-DUTY-006/007.

Preconditions: Approved PWM period range, two channels and independent exact-
input quantization oracle.

**Procedure**

1. Exercise minimum, nominal and maximum approved periods; for each test
   endpoints, nearby interior values, ties and adjacent representable inputs
   around thresholds.
2. Apply both effort signs from stopped or same-direction states and inspect
   register compare/endpoint actions.
3. Check stored duty, quantized duty error, valid compare range and other-
   channel preservation.

**Acceptance criteria**

* Realized modeled duty follows approved nearest-value/tie policy and error
  bound; endpoint mechanisms used when rounded to endpoints.
* No Motor-specific double rounding or invalid register action; peer unchanged.

Evidence: Vector/oracle file with period and float representations, error and
register tables.

9. Target integration verification (IT)
---------------------------------------

The following electrical procedures are conducted with motor power isolated
unless a powered phase is explicitly authorized in Section 4.4. Record actual
signal levels at the relevant MCU or bridge input, not solely firmware logs.
All measured limits require approved P07/P08 criteria. IT-MOTOR-007 and IT-
MOTOR-008 remain deferred.

IT-MOTOR-001 - Startup and shutdown signal states
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Initial and final bridge states;
P05/P07/P08/P09; PWM-INIT-005, PWM-CH-005, PWM-DEINIT-001.

Preconditions: Stage A approved; reset/startup capture configured on both
enable and direction outputs.

**Procedure**

1. Capture power-on/reset, root PWM initialization, both Motor initializations,
   explicit stop and orderly Motor/root shutdown.
2. Use firmware markers for initialization/return boundaries; include resets
   and reinitialization as approved.
3. Inspect transitions for unintended active pulses and record any intervals
   when pins are not software-controlled.

**Acceptance criteria**

* Contract-defined inactive levels and direction states during controlled
  startup/shutdown; no prohibited pulse within instrument resolution.
* Reset/high-impedance intervals are evaluated against board-level policy;
  unresolved inhibit behavior blocks powered testing.

Evidence: Time-aligned waveforms, boot/status log, pin/threshold setup and
pulse detection limit.

IT-MOTOR-002 - Forward and reverse direction signals
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Electrical truth table and wiring;
P05/P07.

Preconditions: Stage A complete wiring review; Motor stopped; instrumented both
direction pins and enable.

**Procedure**

1. Apply approved nonzero forward command, stop; from established stopped
   condition apply reverse command with motor power isolated.
2. Repeat for both Motors and verify actual bridge input mapping.
3. Only if Stage B authorized, verify physical direction independently for each
   direction from verified standstill; do not use rapid reversal.

**Acceptance criteria**

* Pin patterns, enable polarity and side allocation match approved truth table;
  no peer actuation.
* If powered phase applies, observed wheel direction agrees with defined
  forward/reverse and test fixture orientation.

Evidence: Annotated truth table and waveform captures; physical observation
record if applicable.

IT-MOTOR-003 - PWM duty-cycle correspondence
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Measured duty versus effort; P04/P07/P08;
PWM-DUTY-006/007/008.

Preconditions: Stage A, approved clock/period and quantization oracle; suitable
measurement resolution.

**Procedure**

1. Measure stationary waveforms for 0, 0.25, 0.5, 0.75, 1 and near endpoints on
   both channels; repeat for negative effort from stopped in isolated setup.
2. Record requested effort, predicted quantized duty, measured duty, period,
   active width and uncertainty, and endpoint levels.
3. Measure update completion relative to marker against approved PWM/Motor
   deadline; test isolated commands separately from superseded commands.

**Acceptance criteria**

* Duty and endpoints agree with approved quantized reference and measurement
  rule; correct polarity and shared period.
* Update deadline satisfied where approved; inability to resolve endpoint or
  timing is BLOCKED.

Evidence: Oscilloscope captures, measurement table with uncertainty and
decision, status log.

IT-MOTOR-004 - Coast stopping behavior
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Stop signals and physical coast;
P05/P08/P10; PWM-CH-005.

Preconditions: Stage A approved; Stage B only if authorized for normal
stopping.

**Procedure**

1. With isolated motor power, apply active command then zero/Stop; capture
   enable/direction transition for each side.
2. Repeat stop while stopped; inspect both channels for unintended
   reactivation.
3. If Stage B is authorized, observe ordinary stopping from an approved
   operating condition and verify coast behavior using approved observable
   criteria.

**Acceptance criteria**

* Selected bridge enable becomes inactive and direction state matches approved
  coast policy; other channel unaffected.
* Physical coast claim requires powered evidence; zero duty is not evidence
  that rotor has stopped or no current flows.

Evidence: Signal captures, status/stop timing record and approved physical
observation if applicable.

IT-MOTOR-005 - Independent motor operation
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Two-channel actuation independence;
P02/P07/P08; PWM-DUTY-003, PWM-CH-002.

Preconditions: Stage A; simultaneous two-channel instrumentation; Stage B only
if authorized.

**Procedure**

1. Command unequal duties to both; change/stop one while capturing both enable
   and direction signals.
2. Repeat for peer and swap order; measure continuity and compare
   frequency/duty for unaffected channel.
3. If powered phase authorized, independently observe each side while retaining
   approved conditions and abort limits.

**Acceptance criteria**

* Unaffected channel retains approved direction, duty, frequency and pulse
  continuity within measurement limits.
* Actuated side matches command; physical independence is claimed only when the
  powered phase provides evidence.

Evidence: Simultaneous captures, per-side measurements, status log and physical
observations if applicable.

IT-MOTOR-006 - Direction transition and reactivation timing
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Electrical sequencing; P05/P08; PWM-
DUTY-008, PWM-CH-005.

Preconditions: Stage A only by default, approved signal timing boundaries and
adequate multi-channel capture.

**Procedure**

1. Apply active command and attempt direct reversal with isolated power;
   capture output and status.
2. Stop, verify inactive enable, then request opposite direction in isolated
   setup using approved test timing.
3. Capture API markers, enable, both direction pins and peer output; repeat at
   representative PWM phases and directions.

**Acceptance criteria**

* Direct reversal produces no forbidden reverse enable; measured gating
  precedes required direction transition and re-enable follows approved
  criteria.
* No forbidden pulse within approved measurement capability; characterization
  does not establish safe physical reversal.

Evidence: Time-aligned waveforms, measured intervals/uncertainty, status trace
and transient anomaly log.

IT-MOTOR-007 - Physical reversal protection and current characterization
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: DEFERRED; do not execute until prerequisites are approved.

Contract topics / baseline decisions: System-level motor protection;
P06/P08/P10.

Preconditions: DEFERRED. Approved current limits and measurement bandwidth,
motor/bridge ratings, safe mechanical fixture, protection/interlock,
reactivation criterion, approved test procedure and independent safety review
required.

**Procedure**

1. Review approved physical protection requirements and characterize
   prerequisites, instrument readiness and abort method without energizing the
   motor.
2. Once formally released, execute only the approved protected reversal
   protocol under the approved test conditions and supervision; capture
   current, speed or other reactivation criterion and enable/direction signals.
3. Compare all results with approved current, transient and reactivation
   limits; stop on abort conditions and document recovery.

**Acceptance criteria**

* No command permits reactivation before the approved physical criterion;
  measured current and transient behavior conform to approved limits with
  uncertainty.
* Protection and abort/recovery behavior demonstrated under approved scenarios;
  no acceptance until limits and procedure are baselined.

Evidence: Approved protocol and hazard review, calibrated signal/current/speed
evidence, limit comparison and incident/abort records.

IT-MOTOR-008 - Serialized operation under FreeRTOS
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: DEFERRED; do not execute until prerequisites are approved.

Contract topics / baseline decisions: Task/lifecycle synchronization;
P02/P09/P11; PWM-CON-001 through PWM-CON-005.

Preconditions: DEFERRED. Approved task architecture, shared serialization
mechanism, permitted contexts, shutdown protocol and stress/latency criteria.

**Procedure**

1. Review instrumentation and tasks using the approved lock/ownership boundary;
   trace complete Motor operations and all shared PWM access.
2. Exercise scheduled and stress interleavings, both Motors, permitted
   reads/updates, coordinated shutdown and reinitialization according to the
   synchronization policy.
3. Check operation ordering, deadlocks/timeouts, lost updates, unrelated
   resources and absence of calls after shutdown; use isolated power until any
   powered phase explicitly approved.

**Acceptance criteria**

* All governed accesses serialized according to approved policy; no lost
  updates, forbidden context, deadlock or invalid lifecycle access.
* Any defined responsiveness/latency bounds met with adequate evidence;
  separate per-channel locking alone does not prove shared-resource safety.

Evidence: FreeRTOS configuration, task/lock traces, stress seeds/repetitions,
deadline and shutdown evidence.

IT-MOTOR-009 - PWM frequency and signal stability
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Shared period, clock and pulse
consistency; P07/P08; PWM-CFG-001/003, PWM-DUTY-008.

Preconditions: Stage A, confirmed clock mode and tolerance, approved
frequency/stability limits.

**Procedure**

1. Measure frequency at representative interior duties on each channel and
   simultaneously with both active.
2. Change magnitude and stop/restart the peer; compare unaffected channel
   period and continuity before/during/after.
3. Capture sufficient cycles per approved sampling plan; record frequency
   extrema, anomalies and measurement uncertainty.

**Acceptance criteria**

* Measured frequency corresponds to approved clock/period conversion and
  tolerance; no prohibited pulse or interruption.
* Shared period remains unchanged through per-motor operations; endpoints are
  evaluated as static levels, not frequency.

Evidence: Cycle captures, frequency/stability summary and clock configuration.

IT-MOTOR-010 - Repeated initialization and shutdown
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN; proposed procedure.

Contract topics / baseline decisions: Lifecycle repeatability and reuse;
P02/P06/P09/P12; PWM-DEINIT-001 through PWM-DEINIT-004.

Preconditions: Stage A; approved cycle count (proposed 100 full cycles and 100
per-motor cycles, subject to review).

**Procedure**

1. Run repeated full root PWM/Motor initialization, checked nonzero command,
   stop, Motor teardown and root teardown.
2. Run repeated per-Motor teardown/reinitialization while peer retains an
   approved electrical test command, then full shutdown.
3. Capture every status, representative waveform segments and automatically
   flagged anomalies; inspect final state and reuse.

**Acceptance criteria**

* All approved cycles complete successfully with inactive shutdown signals and
  appropriate ownership reuse.
* No peer interruption, progressive failure, unauthorized shared reset or
  unintended actuation.

Evidence: Cycle counter/status log, representative and anomaly waveforms, final
resource evidence.

10. Target sequence and measurement rules
-----------------------------------------

The illustrative sequence below is for isolated motor-power electrical
verification. Duties are expected logical steady-state enable signals, not
measured values. Direction polarity and motor-to-channel mapping require
approved P05/P07. Each step is explicitly checked and held for the approved
observation interval. Repeat with the channel roles exchanged.

.. list-table:: Standalone sequence
   :header-rows: 1
   :widths: 9 49 21 21

   * - Step
     - Operation
     - Left enable duty
     - Right enable duty
   * - 1
     - Root Init; initialize both Motors
     - Inactive
     - Inactive
   * - 2
     - Left +0.25 from stopped
     - 25%
     - Inactive
   * - 3
     - Right -0.75 from stopped
     - 25%
     - 75%
   * - 4
     - Left +0.50
     - 50%
     - 75%
   * - 5
     - Left Stop
     - Inactive
     - 75%
   * - 6
     - Left -0.50 (isolated power; approved electrical transition)
     - 50%
     - 75%
   * - 7
     - Request left +0.50 directly; verify rejection
     - Per approved rejection policy
     - 75%
   * - 8
     - Stop/deinitialize left
     - Inactive
     - 75%
   * - 9
     - Stop/deinitialize right; root Deinit
     - Inactive
     - Inactive

Use the approved PWM clock and period conversion, not a nominal frequency
inferred from an unverified constant. For a confirmed configuration where P is
the total PWM period in clock ticks and f is the PWM clock, T = P/f and
expected active duration is T times quantized duty. The existing PWM plan's
nominal example, P = 25000 and f = 80 MHz, yields T = 312.5 us and 3.2 kHz only
if these assumptions hold. For up/down mode verify how installed TivaWare
represents the period and compare actions.

For a measured value m, expanded uncertainty U and approved allowed interval
[L,H], the proposed conservative decision rule is PASS if [m-U,m+U] lies inside
[L,H]; FAIL if wholly outside; otherwise BLOCKED/inconclusive pending better
evidence or approved alternative decision rule. Specify confidence/uncertainty
method, repeat counts and transient detection limits before testing. For
endpoint and ordering tests use appropriate logic thresholds, timestamp
uncertainty and minimum detectable pulse. Record all deviations; do not
substitute a timing assumption for a measurement.

11. Execution order and dependencies
------------------------------------

.. list-table:: Execution gates
   :header-rows: 1
   :widths: 10 33 57

   * - Stage
     - Activity
     - Entry/exit condition
   * - 1
     - Baseline and review (RV-001 to RV-007)
     - Retrieve controlled Motor/PWM sources/contracts, approve applicable
       P01-P12 decisions, map requirements; unresolved later system policies
       remain visible.
   * - 2
     - Host infrastructure
     - Validate PWM double, D/E GPIO mocks and event log; production CT link
       selection verified; fixtures and fault injections reproducible.
   * - 3
     - Host unit (UT-001 to UT-014)
     - Run isolated tests, sanitizers, review failures and production coverage;
       all applicable cases pass or remain blocked with disposition.
   * - 4
     - Component integration (CT-001 to CT-009)
     - PWM regression passes; production modules linked together; CT results
       and coverage reviewed.
   * - 5
     - Target Stage A (IT-001 to IT-006, IT-009/010)
     - Target build and approved wiring/instrument criteria; motor power
       isolated; confirm electrical evidence and any required PWM target gates.
   * - 6
     - Target Stage B (applicable phases of IT-002/004/005)
     - Stage A accepted, powered test setup authorized and risk controls
       established; no physical reversal tests under this stage.
   * - 7
     - Standalone verification closure
     - Review traceability, unit/CT/target evidence, defects, deviations and
       deferred obligations; approve report or record blocked acceptance.
   * - 8
     - Deferred system integration (IT-007/008)
     - Approved protection/synchronization baselines, dedicated test
       procedures, execution and reviewed evidence required before full system
       acceptance.

Abbreviated stage IDs in this table refer only to the full Motor identifiers in
the activity sections; no objective is renumbered. If a stage exposes a design
defect, revise the affected source or approved contract through change control
and repeat dependent tests, including PWM/SerialPort regression as appropriate.
No powered stage is authorized merely by host success.

12. Coverage and traceability
-----------------------------

* Proposed goal: 100% production Motor line/statement coverage (report tool
  metric precisely) and 100% branch coverage. Report UT and CT measurements
  separately and, if supported, a combined production-only figure. Retain the
  objective-level test mapping and explain covered branches attributable only
  to integration.
* Review every uncovered executable line and branch; infeasible code and
  approved exclusions need analysis, rationale and approval. Do not alter
  production code merely to satisfy coverage; coverage neither proves
  correctness nor substitutes for target measurements.
* Maintain the requirement-to-objective-to-case-to-evidence matrix in the
  companion traceability document. Store exact approved Motor and PWM
  requirement IDs, contract revision, applicability, verification level, case
  ID, expected/actual result, verdict and evidence link. A deferred requirement
  is open, even if a related lower-level test passed.
* Review the matrix bidirectionally. Include system owners for unresolved
  integration obligations; no requirement may be marked verified solely by plan
  text, a mock response or a high coverage number.

13. Evidence management and reporting
-------------------------------------

.. list-table:: Evidence fields for each execution
   :header-rows: 1
   :widths: 25 75

   * - Field
     - Required content
   * - Configuration
     - Objective and case ID; contract/plan revision; source commit and dirty-
       tree state; toolchain/TivaWare versions; host/target build flags and
       exact test command.
   * - Test setup
     - Fixture, inputs (exact float values where relevant), preconditions,
       resource allocation, mock settings/fault injection or board/instrument
       configuration.
   * - Result
     - Expected behavior and criterion reference, actual result/status,
       state/trace or raw measurements, uncertainty, verdict and date/operator.
   * - Artifacts
     - Unity output, sanitizer/static analysis logs, coverage reports, link/map
       file, register/event capture or raw waveform and instrument setup as
       appropriate.
   * - Disposition
     - Defect or deviation ID, impact, responsible owner, corrective action,
       retest scope/evidence and reviewer approval.

Suggested evidence archive: one folder per source revision and execution run,
with objective/case IDs in artifact names. Preserve raw data, not only
screenshots or summaries. Link artifacts from the verification report and
traceability matrix. The plan itself is not a record of execution.

.. list-table:: Verdict definitions
   :header-rows: 1
   :widths: 25 75

   * - Verdict
     - Meaning
   * - NOT RUN
     - No execution performed.
   * - PASS
     - All applicable approved criteria are met with sufficient evidence.
   * - FAIL
     - At least one applicable approved criterion is violated.
   * - BLOCKED
     - Missing prerequisite, approved criterion, capability, evidence or
       inconclusive measurement.
   * - DEFERRED
     - Approved later-stage objective; not executed or accepted at the current
       gate.
   * - N/A (case only)
     - Reviewed inapplicable individual scenario with rationale and mapping;
       cannot hide an applicable objective.

An objective passes only after each applicable case passes and evidence is
reviewed. A failed case takes precedence over blocked/not-run cases; otherwise
incomplete mandatory cases prevent PASS. Proposed or characterization-only
results shall be labeled separately until their criterion is approved. Record
all defect/deviation decisions explicitly; waivers do not turn failed
measurements into PASS.

14. Deferred verification policy
--------------------------------

.. list-table:: Deferred objectives
   :header-rows: 1
   :widths: 20 55 25

   * - Objective
     - Release prerequisites
     - Current disposition
   * - IT-MOTOR-007
     - Approved physical reversal policy, protection/inhibit and recovery
       design, motor/bridge limits, current and reactivation measurement
       method, approved test safety protocol.
     - DEFERRED; system owner to establish protection and approve release.
   * - IT-MOTOR-008
     - Approved FreeRTOS access model, shared serialization covering complete
       Motor operations, PWM ownership, ISR restrictions, shutdown protocol and
       measurable stress/latency criteria.
     - DEFERRED; system owner to approve RTOS integration and release.

Assign actual owners and planned review milestones in the project tracker
before standalone closure. Both deferred activities retain their IDs and
traceability; they shall not be counted as passed or removed from the
denominator of full system verification. Any change to deferral scope requires
review of risks, dependencies and the contract. If required protection or
synchronization is necessary for the intended operational environment,
deployment in that environment remains blocked until the applicable objective
passes.

15. Verification completion criteria
------------------------------------

.. list-table:: Acceptance gates (proposed)
   :header-rows: 1
   :widths: 25 75

   * - Criterion
     - Standalone component acceptance
   * - Baseline
     - Approved applicable Motor/PWM contracts, plan, expected statuses and
       pin/timing criteria; no unresolved mandatory prerequisite for claimed
       scope.
   * - Review
     - All seven applicable RV objectives passed; unacceptable static-analysis
       findings resolved or formally dispositioned.
   * - Host
     - All applicable 14 UT and 9 CT objectives passed; no failing case;
       required sanitizer runs reviewed.
   * - Coverage
     - Production coverage targets approved and assessed; every gap reviewed
       with documented rationale and approval.
   * - Regression
     - Applicable SerialPort and PWM regression plus Motor tests passed;
       required standalone PWM evidence available.
   * - Target
     - All applicable eight non-deferred IT objectives passed in their required
       approved phases; no unverified electrical claim.
   * - Traceability
     - Every applicable requirement mapped, result and evidence recorded;
       deferred system obligations identified as open.
   * - Evidence
     - Reproducible reviewed test logs, measurement records and verification
       report; no unresolved blocking defect.

Standalone acceptance covers only the approved conditions and completed phases.
If powered phases are necessary to satisfy a requirement, electrical-only
verification is insufficient and acceptance of that requirement remains
blocked. Full Motor subsystem/system acceptance additionally requires IT-
MOTOR-007, IT-MOTOR-008 and all applicable system obligations closed with
evidence. A conditional standalone gate is not approval for unrestricted
physical operation.

16. Verification inventory
--------------------------

.. list-table:: Objective totals
   :header-rows: 1
   :widths: 35 20 20 25

   * - Method
     - Total
     - Not run
     - Deferred
   * - RV
     - 7
     - 7
     - 0
   * - UT
     - 14
     - 14
     - 0
   * - CT
     - 9
     - 9
     - 0
   * - IT
     - 10
     - 8
     - 2
   * - Total
     - 40
     - 38
     - 2

.. list-table:: Complete objective index
   :header-rows: 1
   :widths: 23 57 20

   * - Identifier
     - Objective
     - Initial status
   * - RV-MOTOR-001
     - Architectural compliance with Pattern A
     - NOT RUN
   * - RV-MOTOR-002
     - Resource ownership, lifecycle and concurrency
     - NOT RUN
   * - RV-MOTOR-003
     - Coding standard compliance and static analysis
     - NOT RUN
   * - RV-MOTOR-004
     - TM4C123 and L298N hardware configuration
     - NOT RUN
   * - RV-MOTOR-005
     - Error handling, stopping and reversal protection
     - NOT RUN
   * - RV-MOTOR-006
     - Requirements and contract traceability
     - NOT RUN
   * - RV-MOTOR-007
     - Dependency contracts and interface compliance
     - NOT RUN
   * - UT-MOTOR-001
     - Initialization and ownership
     - NOT RUN
   * - UT-MOTOR-002
     - Argument validation and error precedence
     - NOT RUN
   * - UT-MOTOR-003
     - Peripheral readiness and PWM dependency failures
     - NOT RUN
   * - UT-MOTOR-004
     - Signed effort and duty-cycle mapping
     - NOT RUN
   * - UT-MOTOR-005
     - Direction GPIO configuration
     - NOT RUN
   * - UT-MOTOR-006
     - Direct reversal rejection
     - NOT RUN
   * - UT-MOTOR-007
     - Coast stopping behavior
     - NOT RUN
   * - UT-MOTOR-008
     - Motor independence and resource preservation
     - NOT RUN
   * - UT-MOTOR-009
     - Lifecycle, shutdown failures and ownership release
     - NOT RUN
   * - UT-MOTOR-010
     - PWM and GPIO operation ordering
     - NOT RUN
   * - UT-MOTOR-011
     - Numerical boundary and exceptional input values
     - NOT RUN
   * - UT-MOTOR-012
     - Internal state consistency and failure recovery
     - NOT RUN
   * - UT-MOTOR-013
     - Initialization failure rollback
     - NOT RUN
   * - UT-MOTOR-014
     - Repeated commands and state transitions
     - NOT RUN
   * - CT-MOTOR-001
     - Initialization of two motors using one shared PWM instance
     - NOT RUN
   * - CT-MOTOR-002
     - Effort mapping through the real PWM implementation
     - NOT RUN
   * - CT-MOTOR-003
     - Independent actuation of both motors
     - NOT RUN
   * - CT-MOTOR-004
     - Stopping and restarting individual motors
     - NOT RUN
   * - CT-MOTOR-005
     - Shared PWM lifecycle and resource preservation
     - NOT RUN
   * - CT-MOTOR-006
     - Dependency failure propagation and recovery
     - NOT RUN
   * - CT-MOTOR-007
     - End-to-end PWM and GPIO operation ordering
     - NOT RUN
   * - CT-MOTOR-008
     - Conflicting resource allocation
     - NOT RUN
   * - CT-MOTOR-009
     - PWM quantization and boundary behavior
     - NOT RUN
   * - IT-MOTOR-001
     - Startup and shutdown signal states
     - NOT RUN
   * - IT-MOTOR-002
     - Forward and reverse direction signals
     - NOT RUN
   * - IT-MOTOR-003
     - PWM duty-cycle correspondence
     - NOT RUN
   * - IT-MOTOR-004
     - Coast stopping behavior
     - NOT RUN
   * - IT-MOTOR-005
     - Independent motor operation
     - NOT RUN
   * - IT-MOTOR-006
     - Direction transition and reactivation timing
     - NOT RUN
   * - IT-MOTOR-007
     - Physical reversal protection and current characterization
     - DEFERRED
   * - IT-MOTOR-008
     - Serialized operation under FreeRTOS
     - DEFERRED
   * - IT-MOTOR-009
     - PWM frequency and signal stability
     - NOT RUN
   * - IT-MOTOR-010
     - Repeated initialization and shutdown
     - NOT RUN

17. References and baseline limitations
---------------------------------------

* Littlebot Motor Driver Contract (retrieve controlled revision; not available
  during preparation).
* Littlebot PWM Driver Contract, v0.1, proposed baseline; and PWM Driver
  Verification Plan, v0.1, proposed. Dependency semantics and project
  verification conventions were obtained from these documents.
* Littlebot revised Motor verification proposal (40 objectives, including two
  explicitly deferred activities).
* Littlebot C abstraction standard (Pattern A), architecture and coding-
  standard documents (retrieve applicable revisions).
* Texas Instruments TM4C123GH6PM device documentation and installed TivaWare
  Driver Library documentation/source; actual L298N module documentation and
  wiring (review exact revisions before acceptance).
* Installed Unity, compiler, static-analysis, coverage and FreeRTOS
  documentation, as applicable.

The available PWM documents are drafts; they do not establish hardware
verification. No current Motor contract, production Motor source, exact board
schematic or test execution evidence was available for this plan. Motor-
specific assertions and additional coverage/repeat-count policies therefore
remain proposed, and require project review before acceptance. No hardware
test, static analysis of production Motor source, or compliance certification
is claimed.

