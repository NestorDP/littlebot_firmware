
.. _motor-traceability-matrix:

Motor Driver Requirements Traceability Matrix
=============================================

:Revision: 0.2 (proposed replacement for repository legacy matrix)
:Status: Draft mapping; requirements approval and test execution pending
:Contract baseline: Motor Driver Contract v0.2
:Plan baseline: revised 40-objective verification plan v0.1 (saved draft)
:Dependency baseline: PWM Driver Contract v0.2
:Intended path: docs/verification/motor/traceability_matrix.rst

Purpose and scope
-----------------

This matrix maps all 16 owner-supplied Motor requirement identifiers and
all nine retained supplementary identifiers to the revised 40 verification
objectives. It preserves the six superseded MOT-REQ identifiers as historical
migration entries. No new normative Motor IDs are assigned here. P01-P12
are open baseline decision IDs from the plan and are mapped separately,
including obligations lacking an explicit local requirement. PWM references
are dependency evidence links, not substitutes for full PWM verification.

The repository contract and source were inspected on branch
refactoring_oop_emulation; review configuration and findings are recorded
in :ref:`motor-baseline-review`. The current repository plan/matrix/report
still use older MOT-UT/MOT-IT identifiers; this matrix intentionally follows
the newer 40-objective plan supplied as a separate draft. An integration
commit must migrate plan, matrix and report consistently and preserve
existing Sphinx reference labels.

Upstream Littlebot Workspace docs/system/requirements.rst (main) contains
general system objectives without stable requirement identifiers. An approved
identified Littlebot SRS was not retrieved. Therefore every current row
has upstream ID TBD; no unrelated project SRS or invented parent ID is used.

Mapping and status conventions
------------------------------

* RV: review/static verification; UT: host Motor with mocked PWM;
  CT: host production Motor and PWM with TivaWare/register substitutes;
  IT: physical target integration.
* MAPPED means one or more proposed objectives allocated; it does not mean
  contract approval, test execution, adequacy or PASS.
* The two explicitly deferred objectives are IT-MOTOR-007 and IT-MOTOR-008.
  A requirement remains open if its necessary deferred evidence is missing.
* BLOCKED means an identified requirement conflict or unresolved policy must
  be corrected for acceptance; characterization may proceed.
* All objective execution results are NOT RUN except the two DEFERRED
  objectives. A source-level observation in the baseline review is not
  a completed formal verification result.
* Test-case suffixes (e.g. UT-MOTOR-004-01) are assigned when actual cases
  are implemented, linked here or in the report, and retained across runs.

Forward traceability: owner-supplied requirements
-------------------------------------------------

Requirement descriptions in the tables are short summaries; the normative
wording remains in the reviewed Motor contract. All listed upstream IDs
are TBD as described above. Every listed objective is a planned mapping,
not a verified result. The disposition column gives additional closure concerns.

.. list-table:: Motor requirements (16)
   :header-rows: 1
   :widths: 19 25 35 21

   * - Requirement ID
     - Behavior summary
     - Verification objectives
     - Upstream / disposition
   * - MOTOR-CFG-001
     - One L298N bridge per instance
     - RV-MOTOR-001, RV-MOTOR-002, RV-MOTOR-004, UT-MOTOR-001, UT-MOTOR-008, CT-MOTOR-001,
       CT-MOTOR-003, CT-MOTOR-008, IT-MOTOR-005
     - TBD; P02/P07; confirm board allocation
   * - MOTOR-CFG-002
     - PWM applied to bridge enable
     - RV-MOTOR-004, RV-MOTOR-007, UT-MOTOR-004, CT-MOTOR-002, IT-MOTOR-001, IT-MOTOR-003,
       IT-MOTOR-009
     - TBD; P04/P07/P08; physical wiring pending
   * - MOTOR-CFG-003
     - Two GPIO direction outputs
     - RV-MOTOR-004, UT-MOTOR-005, UT-MOTOR-010, CT-MOTOR-007, IT-MOTOR-002
     - TBD; P05/P07; physical wiring pending
   * - MOTOR-EFF-001
     - Finite normalized command [-1, 1]
     - RV-MOTOR-005, UT-MOTOR-002, UT-MOTOR-004, UT-MOTOR-011, UT-MOTOR-014, CT-MOTOR-009
     - TBD; P03/P04; qualify with lifecycle/reversal preconditions
   * - MOTOR-EFF-002
     - Requested duty equals absolute effort
     - RV-MOTOR-007, UT-MOTOR-004, UT-MOTOR-011, CT-MOTOR-002, CT-MOTOR-009, IT-MOTOR-003
     - TBD; P04; distinguish requested and realized duty
   * - MOTOR-DIR-001
     - Positive effort selects forward
     - RV-MOTOR-004, UT-MOTOR-004, UT-MOTOR-005, UT-MOTOR-014, CT-MOTOR-002, IT-MOTOR-002
     - TBD; P05/P07; physical direction pending
   * - MOTOR-DIR-002
     - Negative effort selects reverse
     - RV-MOTOR-004, UT-MOTOR-004, UT-MOTOR-005, UT-MOTOR-014, CT-MOTOR-002, IT-MOTOR-002
     - TBD; P05/P07; physical direction pending
   * - MOTOR-DIR-003
     - Update both direction inputs with one masked write
     - RV-MOTOR-004, UT-MOTOR-005, UT-MOTOR-010, CT-MOTOR-007
     - TBD; P05/P07; mock checks combined mask
   * - MOTOR-DIR-004
     - Disable allocated PWM before direction change
     - RV-MOTOR-005, UT-MOTOR-010, CT-MOTOR-007, IT-MOTOR-001, IT-MOTOR-006
     - TBD; P05/P08; electrical timing pending
   * - MOTOR-DIR-005
     - Opposite-direction actuation complies with system protection policy
     - RV-MOTOR-005, UT-MOTOR-006, UT-MOTOR-014, CT-MOTOR-004, CT-MOTOR-007, IT-MOTOR-006,
       IT-MOTOR-007
     - TBD; P05/P10; physical policy open; IT-MOTOR-007 deferred
   * - MOTOR-STOP-001
     - Zero effort disables corresponding bridge
     - RV-MOTOR-005, UT-MOTOR-004, UT-MOTOR-007, UT-MOTOR-011, UT-MOTOR-012, CT-MOTOR-004,
       IT-MOTOR-004
     - TBD; P05/P06; distinguish logical and physical
   * - MOTOR-STOP-002
     - Coast is default stop
     - RV-MOTOR-004, RV-MOTOR-005, UT-MOTOR-007, CT-MOTOR-004, IT-MOTOR-004
     - TBD; P05/P07; bridge truth table and physical phase
   * - MOTOR-STOP-003
     - Clear stored effort and duty on stopping
     - RV-MOTOR-005, UT-MOTOR-007, UT-MOTOR-009, UT-MOTOR-012, CT-MOTOR-004, IT-MOTOR-004
     - TBD; P05/P06; check GetEffort and PWM GetDutyCycle
   * - MOTOR-STOP-004
     - Stopping one motor does not interrupt peer
     - RV-MOTOR-002, UT-MOTOR-007, UT-MOTOR-008, CT-MOTOR-003, CT-MOTOR-004, CT-MOTOR-005,
       IT-MOTOR-005, IT-MOTOR-009
     - TBD; P02/P08; simultaneous target evidence
   * - MOTOR-INIT-001
     - Successful Init leaves bridge disabled
     - RV-MOTOR-002, RV-MOTOR-004, UT-MOTOR-001, UT-MOTOR-003, UT-MOTOR-010, UT-MOTOR-013,
       CT-MOTOR-001, CT-MOTOR-007, IT-MOTOR-001, IT-MOTOR-010
     - TBD; P06/P07/P09; startup transient pending
   * - MOTOR-DEINIT-001
     - Disable before ownership release
     - RV-MOTOR-002, RV-MOTOR-005, UT-MOTOR-009, UT-MOTOR-010, CT-MOTOR-005, CT-MOTOR-007,
       IT-MOTOR-001, IT-MOTOR-010
     - TBD; P06/P09; failures retain ownership

Forward traceability: retained supplementary requirements
---------------------------------------------------------

These nine requirements are still proposed in Motor contract v0.2. MOT-REQ-003 is not
silently retired: its literal operation-table interpretation is incompatible with the
implementation, so RV-MOTOR-001/007 review the conflict, while UT-MOTOR-003/CT-MOTOR-006
cover status handling only under the proposed amendment. The retained dispatch
requirement is not verified by these latter cases. MOT-REQ-010 and MOT-REQ-015 also have
specific blocking findings in the review.

.. list-table:: Supplementary requirements (9)
   :header-rows: 1
   :widths: 19 25 35 21

   * - Requirement ID
     - Behavior summary
     - Verification objectives
     - Upstream / disposition
   * - MOT-REQ-002
     - Reject invalid arguments without unsafe changes
     - RV-MOTOR-003, RV-MOTOR-005, UT-MOTOR-002, UT-MOTOR-011
     - TBD; P03; exact status and no-effect policy proposed
   * - MOT-REQ-003
     - Dispatch to configured backend and propagate result
     - RV-MOTOR-001, RV-MOTOR-007, UT-MOTOR-003, CT-MOTOR-006
     - TBD; BLOCKED: Pattern B conflicts with actual Pattern A; candidate status mapping
       only; approve amendment or supersession
   * - MOT-REQ-004
     - Independent instances/configuration isolated
     - RV-MOTOR-002, UT-MOTOR-001, UT-MOTOR-008, CT-MOTOR-001, CT-MOTOR-003, CT-MOTOR-008,
       IT-MOTOR-005, IT-MOTOR-010
     - TBD; P02/P09; fixed sides and channel allocation
   * - MOT-REQ-005
     - Enforce command range
     - RV-MOTOR-005, UT-MOTOR-002, UT-MOTOR-004, UT-MOTOR-011, CT-MOTOR-009
     - TBD; P03/P04; invalid nonfinite input
   * - MOT-REQ-010
     - Report backend failures and attempt non-driving state
     - RV-MOTOR-005, RV-MOTOR-007, UT-MOTOR-003, UT-MOTOR-009, UT-MOTOR-012, UT-MOTOR-013,
       CT-MOTOR-006
     - TBD; BLOCKED: BR-03/04/05; no target fault claim; recovery/inhibit policy pending
   * - MOT-REQ-011
     - Reject drive outside initialized lifecycle
     - RV-MOTOR-002, UT-MOTOR-002, UT-MOTOR-009, UT-MOTOR-014, CT-MOTOR-005, CT-MOTOR-006,
       IT-MOTOR-010
     - TBD; P03/P09; root sequencing
   * - MOT-REQ-013
     - Avoid modifying unowned resources
     - RV-MOTOR-002, RV-MOTOR-004, UT-MOTOR-005, UT-MOTOR-008, UT-MOTOR-009, CT-MOTOR-003,
       CT-MOTOR-005, CT-MOTOR-007, CT-MOTOR-008, IT-MOTOR-005, IT-MOTOR-009
     - TBD; P02/P07; unrelated resource preservation
   * - MOT-REQ-014
     - Map drive magnitude per scaling and rounding policy
     - RV-MOTOR-007, UT-MOTOR-004, UT-MOTOR-011, CT-MOTOR-002, CT-MOTOR-009, IT-MOTOR-003
     - TBD; P04; PWM v0.2 independent oracle
   * - MOT-REQ-015
     - Handle partial initialization without leaving active drive
     - RV-MOTOR-002, RV-MOTOR-005, UT-MOTOR-003, UT-MOTOR-013, CT-MOTOR-006, CT-MOTOR-007,
       IT-MOTOR-001
     - TBD; BLOCKED: BR-05; inactive borrowed channel precondition, failure recovery and
       inhibit pending

Superseded identifiers (history only)
-------------------------------------

.. list-table:: Contract v0.2 migration (excluded from active denominator)
   :header-rows: 1
   :widths: 30 70

   * - Historical ID
     - Replaced by
   * - MOT-REQ-001
     - MOTOR-INIT-001
   * - MOT-REQ-006
     - MOTOR-DIR-001, MOTOR-EFF-002
   * - MOT-REQ-007
     - MOTOR-DIR-002, MOTOR-EFF-002
   * - MOT-REQ-008
     - MOTOR-STOP-001, MOTOR-STOP-002, MOTOR-STOP-003, MOTOR-STOP-004
   * - MOT-REQ-009
     - MOTOR-DIR-003, MOTOR-DIR-004, MOTOR-DIR-005
   * - MOT-REQ-012
     - MOTOR-DEINIT-001

Baseline-decision and verification-governance traceability
----------------------------------------------------------

These mappings cover objectives such as RV-MOTOR-006 and IT-MOTOR-008 that address
project governance or system obligations rather than a complete named Motor requirement.
No P-label may be counted as an approved normative requirement; allocate approved IDs
during baseline reconciliation where appropriate.

.. list-table:: Decision-to-objective mapping
   :header-rows: 1
   :widths: 12 36 52

   * - Decision
     - Topic
     - Planned objectives
   * - P01
     - Pattern A/API, caller storage and GetEffort
     - RV-MOTOR-001, RV-MOTOR-003, RV-MOTOR-007, UT-MOTOR-002, UT-MOTOR-009, UT-MOTOR-012,
       UT-MOTOR-014
   * - P02
     - Exclusive side ownership/shared root
     - RV-MOTOR-002, RV-MOTOR-007, UT-MOTOR-001, UT-MOTOR-008, UT-MOTOR-009, CT-MOTOR-001,
       CT-MOTOR-005, CT-MOTOR-008
   * - P03
     - Status precedence, nulls, validation side effects
     - RV-MOTOR-003, RV-MOTOR-005, UT-MOTOR-002, UT-MOTOR-003, UT-MOTOR-011, UT-MOTOR-012
   * - P04
     - Float magnitude, numerical bounds, tiny nonzero logical direction
     - RV-MOTOR-007, UT-MOTOR-004, UT-MOTOR-011, CT-MOTOR-002, CT-MOTOR-009, IT-MOTOR-003,
       IT-MOTOR-009
   * - P05
     - Exact stop state and logical reversal
     - RV-MOTOR-005, UT-MOTOR-006, UT-MOTOR-007, UT-MOTOR-010, UT-MOTOR-014, CT-MOTOR-004,
       CT-MOTOR-007, IT-MOTOR-004, IT-MOTOR-006
   * - P06
     - Finite readiness, safe attempt, rollback, state, recovery
     - RV-MOTOR-002, RV-MOTOR-005, RV-MOTOR-007, UT-MOTOR-003, UT-MOTOR-009, UT-MOTOR-010,
       UT-MOTOR-012, UT-MOTOR-013, CT-MOTOR-006
   * - P07
     - Board allocation, GPIO truth table, shared peripheral configuration
     - RV-MOTOR-004, UT-MOTOR-005, UT-MOTOR-008, CT-MOTOR-001, CT-MOTOR-003, CT-MOTOR-008,
       IT-MOTOR-001, IT-MOTOR-002, IT-MOTOR-005, IT-MOTOR-009
   * - P08
     - Output ordering, update deadline, timing limits, instrumentation
     - RV-MOTOR-004, RV-MOTOR-005, UT-MOTOR-010, CT-MOTOR-007, IT-MOTOR-003, IT-MOTOR-006,
       IT-MOTOR-009
   * - P09
     - Lifecycle, GetEffort, stop idempotence and ownership on shutdown
     - RV-MOTOR-002, UT-MOTOR-001, UT-MOTOR-009, UT-MOTOR-012, UT-MOTOR-014, CT-MOTOR-005,
       IT-MOTOR-010
   * - P10
     - System physical reversal protection and current
     - RV-MOTOR-005, IT-MOTOR-007
   * - P11
     - Caller serialization and actual RTOS scheduling
     - RV-MOTOR-002, RV-MOTOR-007, IT-MOTOR-008
   * - P12
     - Static-analysis and coverage, evidence and requirements mapping
     - RV-MOTOR-003, RV-MOTOR-006, IT-MOTOR-010

Dependency-contract traceability
--------------------------------

Only PWM requirements relevant to Motor interaction are listed. These references cannot
establish independent PWM contract coverage; the PWM report and regression remain
prerequisites. For the PWM v0.2 numerical model, use exact accepted float and
Q=floor((P/2)*D+0.5), with a duty-domain bound 1/P, not an assumed ideal decimal float.
The bridge's allowable operating frequency is a separate board-level decision.

.. list-table:: PWM obligations and Motor objectives
   :header-rows: 1
   :widths: 36 28 36

   * - PWM requirement IDs
     - Dependency obligation
     - Verification objectives
   * - PWM-OWN-001, PWM-OWN-002, PWM-OWN-003, PWM-OWN-004, PWM-OWN-005
     - Root owns shared instance; motors borrow fixed channel; preserve unrelated
       resources and reject owner conflict
     - RV-MOTOR-002, RV-MOTOR-007, UT-MOTOR-001, UT-MOTOR-008, CT-MOTOR-001, CT-MOTOR-003,
       CT-MOTOR-005, CT-MOTOR-008
   * - PWM-INIT-001, PWM-INIT-002, PWM-INIT-003, PWM-INIT-004, PWM-INIT-005
     - Root Init once, both outputs inactive, bounded waits and safe rollback
     - RV-MOTOR-004, RV-MOTOR-005, CT-MOTOR-001, CT-MOTOR-006, IT-MOTOR-001
   * - PWM-CFG-001, PWM-CFG-002, PWM-CFG-003
     - Shared supported even period and no runtime reconfiguration
     - RV-MOTOR-004, CT-MOTOR-001, CT-MOTOR-003, CT-MOTOR-005, CT-MOTOR-009, IT-MOTOR-003,
       IT-MOTOR-009
   * - PWM-DUTY-001, PWM-DUTY-002, PWM-DUTY-003, PWM-DUTY-004, PWM-DUTY-005
     - Valid commands, storage and independent behavior; no readback claim of measured
       duty
     - RV-MOTOR-007, UT-MOTOR-004, UT-MOTOR-008, UT-MOTOR-011, CT-MOTOR-002, CT-MOTOR-003,
       CT-MOTOR-004, IT-MOTOR-003
   * - PWM-DUTY-006, PWM-DUTY-007, PWM-DUTY-008
     - Zero/full endpoints, exact nearest duty oracle, documented update deadline
     - RV-MOTOR-004, RV-MOTOR-007, CT-MOTOR-002, CT-MOTOR-009, IT-MOTOR-003, IT-MOTOR-006,
       IT-MOTOR-009
   * - PWM-CH-001, PWM-CH-002, PWM-CH-003, PWM-CH-004, PWM-CH-005
     - Independent enable/disable; disable preserves duty until Motor explicitly clears;
       inactive when disabled
     - RV-MOTOR-007, UT-MOTOR-007, UT-MOTOR-008, UT-MOTOR-010, CT-MOTOR-003, CT-MOTOR-004,
       CT-MOTOR-007, IT-MOTOR-001, IT-MOTOR-004, IT-MOTOR-005, IT-MOTOR-006
   * - PWM-VAL-001, PWM-VAL-002, PWM-VAL-003, PWM-VAL-004, PWM-VAL-005, PWM-VAL-006
     - Public API preconditions and status semantics
     - RV-MOTOR-007, UT-MOTOR-002, UT-MOTOR-003, CT-MOTOR-006
   * - PWM-ERR-001, PWM-ERR-002
     - Observable errors and external inhibit/recovery
     - RV-MOTOR-005, RV-MOTOR-007, UT-MOTOR-003, UT-MOTOR-012, UT-MOTOR-013, CT-MOTOR-006
   * - PWM-DEINIT-001, PWM-DEINIT-002, PWM-DEINIT-003, PWM-DEINIT-004
     - Root-only teardown after Motor users quiesce; resources preserved
     - RV-MOTOR-002, RV-MOTOR-007, CT-MOTOR-005, IT-MOTOR-001, IT-MOTOR-010
   * - PWM-CON-001, PWM-CON-002, PWM-CON-003, PWM-CON-004, PWM-CON-005
     - Complete-operation caller serialization, no ISR, exclusive root lifecycle
     - RV-MOTOR-002, RV-MOTOR-007, IT-MOTOR-008

Reverse traceability: every revised verification objective
----------------------------------------------------------

Generated directly from forward and decision mappings to prevent inconsistent links. PWM
dependency mappings are maintained in the separate dependency table above. A dash means
no direct Motor requirement allocation; decision/governance allocation is intentional.
No case is passed. A NOT RUN objective can still be blocked for acceptance by an
unresolved requirement or prerequisite.

RV verification
~~~~~~~~~~~~~~~

.. list-table:: RV reverse mapping
   :header-rows: 1
   :widths: 17 30 31 12 10

   * - Objective ID
     - Objective
     - Motor requirement IDs
     - Decisions
     - Execution status
   * - RV-MOTOR-001
     - Architectural compliance with Pattern A
     - MOTOR-CFG-001, MOT-REQ-003
     - P01
     - NOT RUN
   * - RV-MOTOR-002
     - Resource ownership, lifecycle and concurrency
     - MOTOR-CFG-001, MOTOR-STOP-004, MOTOR-INIT-001, MOTOR-DEINIT-001, MOT-REQ-004,
       MOT-REQ-011, MOT-REQ-013, MOT-REQ-015
     - P02, P06, P09, P11
     - NOT RUN
   * - RV-MOTOR-003
     - Coding standard compliance and static analysis
     - MOT-REQ-002
     - P01, P03, P12
     - NOT RUN
   * - RV-MOTOR-004
     - TM4C123 and L298N hardware configuration
     - MOTOR-CFG-001, MOTOR-CFG-002, MOTOR-CFG-003, MOTOR-DIR-001, MOTOR-DIR-002,
       MOTOR-DIR-003, MOTOR-STOP-002, MOTOR-INIT-001, MOT-REQ-013
     - P07, P08
     - NOT RUN
   * - RV-MOTOR-005
     - Error handling, stopping and reversal protection
     - MOTOR-EFF-001, MOTOR-DIR-004, MOTOR-DIR-005, MOTOR-STOP-001, MOTOR-STOP-002,
       MOTOR-STOP-003, MOTOR-DEINIT-001, MOT-REQ-002, MOT-REQ-005, MOT-REQ-010,
       MOT-REQ-015
     - P03, P05, P06, P08, P10
     - NOT RUN
   * - RV-MOTOR-006
     - Requirements and contract traceability
     - —
     - P12
     - NOT RUN
   * - RV-MOTOR-007
     - Dependency contracts and interface compliance
     - MOTOR-CFG-002, MOTOR-EFF-002, MOT-REQ-003, MOT-REQ-010, MOT-REQ-014
     - P01, P02, P04, P06, P11
     - NOT RUN

UT verification
~~~~~~~~~~~~~~~

.. list-table:: UT reverse mapping
   :header-rows: 1
   :widths: 17 30 31 12 10

   * - Objective ID
     - Objective
     - Motor requirement IDs
     - Decisions
     - Execution status
   * - UT-MOTOR-001
     - Initialization and ownership
     - MOTOR-CFG-001, MOTOR-INIT-001, MOT-REQ-004
     - P02, P09
     - NOT RUN
   * - UT-MOTOR-002
     - Argument validation and error precedence
     - MOTOR-EFF-001, MOT-REQ-002, MOT-REQ-005, MOT-REQ-011
     - P01, P03
     - NOT RUN
   * - UT-MOTOR-003
     - Peripheral readiness and PWM dependency failures
     - MOTOR-INIT-001, MOT-REQ-003, MOT-REQ-010, MOT-REQ-015
     - P03, P06
     - NOT RUN
   * - UT-MOTOR-004
     - Signed effort and duty-cycle mapping
     - MOTOR-CFG-002, MOTOR-EFF-001, MOTOR-EFF-002, MOTOR-DIR-001, MOTOR-DIR-002,
       MOTOR-STOP-001, MOT-REQ-005, MOT-REQ-014
     - P04
     - NOT RUN
   * - UT-MOTOR-005
     - Direction GPIO configuration
     - MOTOR-CFG-003, MOTOR-DIR-001, MOTOR-DIR-002, MOTOR-DIR-003, MOT-REQ-013
     - P07
     - NOT RUN
   * - UT-MOTOR-006
     - Direct reversal rejection
     - MOTOR-DIR-005
     - P05
     - NOT RUN
   * - UT-MOTOR-007
     - Coast stopping behavior
     - MOTOR-STOP-001, MOTOR-STOP-002, MOTOR-STOP-003, MOTOR-STOP-004
     - P05
     - NOT RUN
   * - UT-MOTOR-008
     - Motor independence and resource preservation
     - MOTOR-CFG-001, MOTOR-STOP-004, MOT-REQ-004, MOT-REQ-013
     - P02, P07
     - NOT RUN
   * - UT-MOTOR-009
     - Lifecycle, shutdown failures and ownership release
     - MOTOR-STOP-003, MOTOR-DEINIT-001, MOT-REQ-010, MOT-REQ-011, MOT-REQ-013
     - P01, P02, P06, P09
     - NOT RUN
   * - UT-MOTOR-010
     - PWM and GPIO operation ordering
     - MOTOR-CFG-003, MOTOR-DIR-003, MOTOR-DIR-004, MOTOR-INIT-001, MOTOR-DEINIT-001
     - P05, P06, P08
     - NOT RUN
   * - UT-MOTOR-011
     - Numerical boundary and exceptional input values
     - MOTOR-EFF-001, MOTOR-EFF-002, MOTOR-STOP-001, MOT-REQ-002, MOT-REQ-005, MOT-REQ-014
     - P03, P04
     - NOT RUN
   * - UT-MOTOR-012
     - Internal state consistency and failure recovery
     - MOTOR-STOP-001, MOTOR-STOP-003, MOT-REQ-010
     - P01, P03, P06, P09
     - NOT RUN
   * - UT-MOTOR-013
     - Initialization failure rollback
     - MOTOR-INIT-001, MOT-REQ-010, MOT-REQ-015
     - P06
     - NOT RUN
   * - UT-MOTOR-014
     - Repeated commands and state transitions
     - MOTOR-EFF-001, MOTOR-DIR-001, MOTOR-DIR-002, MOTOR-DIR-005, MOT-REQ-011
     - P01, P05, P09
     - NOT RUN

CT verification
~~~~~~~~~~~~~~~

.. list-table:: CT reverse mapping
   :header-rows: 1
   :widths: 17 30 31 12 10

   * - Objective ID
     - Objective
     - Motor requirement IDs
     - Decisions
     - Execution status
   * - CT-MOTOR-001
     - Initialization of two motors using one shared PWM instance
     - MOTOR-CFG-001, MOTOR-INIT-001, MOT-REQ-004
     - P02, P07
     - NOT RUN
   * - CT-MOTOR-002
     - Effort mapping through the real PWM implementation
     - MOTOR-CFG-002, MOTOR-EFF-002, MOTOR-DIR-001, MOTOR-DIR-002, MOT-REQ-014
     - P04
     - NOT RUN
   * - CT-MOTOR-003
     - Independent actuation of both motors
     - MOTOR-CFG-001, MOTOR-STOP-004, MOT-REQ-004, MOT-REQ-013
     - P07
     - NOT RUN
   * - CT-MOTOR-004
     - Stopping and restarting individual motors
     - MOTOR-DIR-005, MOTOR-STOP-001, MOTOR-STOP-002, MOTOR-STOP-003, MOTOR-STOP-004
     - P05
     - NOT RUN
   * - CT-MOTOR-005
     - Shared PWM lifecycle and resource preservation
     - MOTOR-STOP-004, MOTOR-DEINIT-001, MOT-REQ-011, MOT-REQ-013
     - P02, P09
     - NOT RUN
   * - CT-MOTOR-006
     - Dependency failure propagation and recovery
     - MOT-REQ-003, MOT-REQ-010, MOT-REQ-011, MOT-REQ-015
     - P06
     - NOT RUN
   * - CT-MOTOR-007
     - End-to-end PWM and GPIO operation ordering
     - MOTOR-CFG-003, MOTOR-DIR-003, MOTOR-DIR-004, MOTOR-DIR-005, MOTOR-INIT-001,
       MOTOR-DEINIT-001, MOT-REQ-013, MOT-REQ-015
     - P05, P08
     - NOT RUN
   * - CT-MOTOR-008
     - Conflicting resource allocation
     - MOTOR-CFG-001, MOT-REQ-004, MOT-REQ-013
     - P02, P07
     - NOT RUN
   * - CT-MOTOR-009
     - PWM quantization and boundary behavior
     - MOTOR-EFF-001, MOTOR-EFF-002, MOT-REQ-005, MOT-REQ-014
     - P04
     - NOT RUN

IT verification
~~~~~~~~~~~~~~~

.. list-table:: IT reverse mapping
   :header-rows: 1
   :widths: 17 30 31 12 10

   * - Objective ID
     - Objective
     - Motor requirement IDs
     - Decisions
     - Execution status
   * - IT-MOTOR-001
     - Startup and shutdown signal states
     - MOTOR-CFG-002, MOTOR-DIR-004, MOTOR-INIT-001, MOTOR-DEINIT-001, MOT-REQ-015
     - P07
     - NOT RUN
   * - IT-MOTOR-002
     - Forward and reverse direction signals
     - MOTOR-CFG-003, MOTOR-DIR-001, MOTOR-DIR-002
     - P07
     - NOT RUN
   * - IT-MOTOR-003
     - PWM duty-cycle correspondence
     - MOTOR-CFG-002, MOTOR-EFF-002, MOT-REQ-014
     - P04, P08
     - NOT RUN
   * - IT-MOTOR-004
     - Coast stopping behavior
     - MOTOR-STOP-001, MOTOR-STOP-002, MOTOR-STOP-003
     - P05
     - NOT RUN
   * - IT-MOTOR-005
     - Independent motor operation
     - MOTOR-CFG-001, MOTOR-STOP-004, MOT-REQ-004, MOT-REQ-013
     - P07
     - NOT RUN
   * - IT-MOTOR-006
     - Direction transition and reactivation timing
     - MOTOR-DIR-004, MOTOR-DIR-005
     - P05, P08
     - NOT RUN
   * - IT-MOTOR-007
     - Physical reversal protection and current characterization
     - MOTOR-DIR-005
     - P10
     - DEFERRED
   * - IT-MOTOR-008
     - Serialized operation under FreeRTOS
     - —
     - P11
     - DEFERRED
   * - IT-MOTOR-009
     - PWM frequency and signal stability
     - MOTOR-CFG-002, MOTOR-STOP-004, MOT-REQ-013
     - P04, P07, P08
     - NOT RUN
   * - IT-MOTOR-010
     - Repeated initialization and shutdown
     - MOTOR-INIT-001, MOTOR-DEINIT-001, MOT-REQ-004, MOT-REQ-011
     - P09, P12
     - NOT RUN

Legacy verification-case migration
----------------------------------

The following crosswalk preserves references to the repository's 15 MOT-UT and eight
MOT-IT cases. It is a migration aid, not equivalence or transferred evidence. The new
plan is more detailed and the semantics of reversal and dependency errors have changed.
Retain historical logs under their original case ID and retest under revised criteria.

.. list-table:: Legacy case crosswalk
   :header-rows: 1
   :widths: 21 43 36

   * - Previous ID
     - New objectives
     - Qualification
   * - MOT-UT-001
     - UT-MOTOR-001, CT-MOTOR-001
     - Re-evaluate stimulus and acceptance criteria; no result transferred.
   * - MOT-UT-002
     - UT-MOTOR-002
     - Re-evaluate stimulus and acceptance criteria; no result transferred.
   * - MOT-UT-003
     - RV-MOTOR-001, RV-MOTOR-007, UT-MOTOR-003, CT-MOTOR-006
     - Dispatch requirement conflict; no literal dispatch coverage.
   * - MOT-UT-004
     - UT-MOTOR-008, CT-MOTOR-003
     - Re-evaluate stimulus and acceptance criteria; no result transferred.
   * - MOT-UT-005
     - UT-MOTOR-011
     - Re-evaluate stimulus and acceptance criteria; no result transferred.
   * - MOT-UT-006
     - UT-MOTOR-004, UT-MOTOR-005
     - Re-evaluate stimulus and acceptance criteria; no result transferred.
   * - MOT-UT-007
     - UT-MOTOR-004, UT-MOTOR-005
     - Re-evaluate stimulus and acceptance criteria; no result transferred.
   * - MOT-UT-008
     - UT-MOTOR-007
     - Re-evaluate stimulus and acceptance criteria; no result transferred.
   * - MOT-UT-009
     - UT-MOTOR-006, UT-MOTOR-010, CT-MOTOR-007
     - Re-evaluate stimulus and acceptance criteria; no result transferred.
   * - MOT-UT-010
     - UT-MOTOR-003, UT-MOTOR-012, CT-MOTOR-006
     - Re-evaluate stimulus and acceptance criteria; no result transferred.
   * - MOT-UT-011
     - UT-MOTOR-002, UT-MOTOR-009, UT-MOTOR-014
     - Re-evaluate stimulus and acceptance criteria; no result transferred.
   * - MOT-UT-012
     - UT-MOTOR-009, CT-MOTOR-005
     - Re-evaluate stimulus and acceptance criteria; no result transferred.
   * - MOT-UT-013
     - UT-MOTOR-008, CT-MOTOR-003
     - Re-evaluate stimulus and acceptance criteria; no result transferred.
   * - MOT-UT-014
     - UT-MOTOR-004, UT-MOTOR-011, CT-MOTOR-009
     - Re-evaluate stimulus and acceptance criteria; no result transferred.
   * - MOT-UT-015
     - UT-MOTOR-013, CT-MOTOR-006
     - Re-evaluate stimulus and acceptance criteria; no result transferred.
   * - MOT-IT-001
     - IT-MOTOR-001, IT-MOTOR-010
     - Re-evaluate stimulus and acceptance criteria; no result transferred.
   * - MOT-IT-002
     - IT-MOTOR-002
     - Re-evaluate stimulus and acceptance criteria; no result transferred.
   * - MOT-IT-003
     - IT-MOTOR-004
     - Re-evaluate stimulus and acceptance criteria; no result transferred.
   * - MOT-IT-004
     - IT-MOTOR-006, IT-MOTOR-007
     - Legacy reversal timing does not imply approved physical reversal.
   * - MOT-IT-005
     - CT-MOTOR-006, IT-MOTOR-007
     - Legacy target fault injection is not assumed feasible; use reachable/inhibited
       protocol only after approval.
   * - MOT-IT-006
     - IT-MOTOR-001, IT-MOTOR-010
     - Re-evaluate stimulus and acceptance criteria; no result transferred.
   * - MOT-IT-007
     - IT-MOTOR-005
     - Re-evaluate stimulus and acceptance criteria; no result transferred.
   * - MOT-IT-008
     - IT-MOTOR-003, IT-MOTOR-009
     - Re-evaluate stimulus and acceptance criteria; no result transferred.

Upstream requirement traceability
---------------------------------

The reviewed Workspace system requirements page provides only general unnumbered
statements. The themes below identify likely parents for later review; they are not
formal SRS or system requirement mappings. Obtain the actual approved hierarchy, record
original IDs and revision, and review allocation with the system owner.

.. list-table:: Candidate parent themes (not approved IDs)
   :header-rows: 1
   :widths: 35 45 20

   * - Workspace system theme (paraphrase)
     - Motor contract/decision allocation
     - Formal parent
   * - Independent component testing
     - MOT-REQ-004; P12; UT and CT objectives
     - TBD
   * - Clear embedded, hardware and ROS interfaces
     - MOTOR-CFG-001/002/003; MOT-REQ-003; P01/P02/P07
     - TBD
   * - Make failures and unsafe conditions visible
     - MOT-REQ-010/015; MOTOR-DIR-005; P06/P10/P11
     - TBD
   * - Support physical hardware and simulation
     - MOTOR-EFF-001/002; MOTOR-DIR-001/002; MOTOR-STOP-001/002/003/004; P04/P05/P07/P08
     - TBD
   * - Reproducible build and configuration
     - P12 and RV-MOTOR-003/006
     - TBD

Case-level evidence and report linkage
--------------------------------------


The following is a template example, not an implemented test or result.

.. list-table::
   :header-rows: 1
   :widths: 27 73

   * - Field
     - Example / expected entry
   * - Requirement
     - MOTOR-DIR-005 (logical rejection portion only; physical completion deferred)
   * - Objective and case
     - UT-MOTOR-006 / UT-MOTOR-006-01 (proposed case)
   * - Expected
     - Opposite nonzero command rejected with REVERSAL_REQUIRED and no
       direction/PWM/state change (after P05 approved).
   * - Actual result
     - Not executed
   * - Evidence path / issue
     - TBD
   * - Baseline and verdict
     - Contract revision, source commit and run ID TBD; NOT RUN

For every implemented case record stable case ID, test file/function, requirement
ID(s), objective ID, expected and actual outcomes, source and contract revisions,
environment, raw artifact path, verdict, issue/deviation and reviewer.
Objective results roll up from applicable case results; requirement results roll
up from all necessary objectives, not any single passing objective. Do not
claim verified hardware from host evidence.

Acceptance requires reconciled and approved criteria, resolved baseline findings,
all required UT/CT/IT results and independent relevant PWM/SerialPort evidence.
For P10/P11, defer neither the requirement nor the risk invisibly: identify owner
and release prerequisites, then record IT-MOTOR-007 and IT-MOTOR-008 evidence
before full system verification closure.

Traceability assessment
-----------------------

.. list-table:: Mapping inventory
   :header-rows: 1
   :widths: 45 55

   * - Measure
     - Count / status
   * - Owner-supplied Motor IDs
     - 16 mapped of 16
   * - Retained proposed supplementary IDs
     - 9 mapped of 9; dispatch/failure/startup gaps flagged
   * - Current/proposed Motor ID planned allocation
     - 25 of 25 (100% planned mapping; not approval or verification coverage)
   * - Superseded legacy Motor IDs
     - 6 historical; excluded from current denominator
   * - Revised objectives
     - 40 of 40 have requirement or baseline-decision mapping; 38 directly to at least one
       Motor ID and 2 decision/governance only
   * - RV / UT / CT / IT
     - 7 / 14 / 9 / 10
   * - Execution status
     - 38 NOT RUN; 2 DEFERRED; 0 PASS
   * - Upstream identified parent coverage
     - 0 of 25 formal parent IDs assigned; all 25 pending
   * - Unresolved key requirement issues
     - MOT-REQ-003, MOT-REQ-010, MOT-REQ-015; MOTOR-DIR-005 physical protection pending
   * - Formal baseline and implementation approval
     - NOT APPROVED; see baseline review

Before integrating: review this matrix against the exact approved Motor revision,
resolve the P-decision register, update the revised plan's previous PWM v0.1 and
missing-source notes, retain the canonical Sphinx labels motor-verification-plan and
motor-traceability-matrix (add aliases if needed), add baseline_review to the Motor
index, and update verification_report from the obsolete 23 cases to the 40-objective
inventory. The existing source and repository documents are not changed by these draft
deliverables.

