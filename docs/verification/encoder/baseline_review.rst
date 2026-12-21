.. _encoder-baseline-review:

Encoder Requirements Baseline Review
====================================

:Revision: 0.1
:Date: 2026-12-21
:Review disposition: Conditional proposal; acceptance blocked by open decisions
:Scope: Legacy Encoder review and proposed contract v0.1

1. Review scope and authority
-----------------------------

This document records source and hardware documentation review against
:ref:`encoder-hardware-review`. The normative candidate clauses are in
:ref:`encoder-requirements` and :ref:`encoder-driver-contract`.
No identified approved encoder-specific SRS, sign-off, hardware test or
bench calibration was available. The workspace general requirement topics
are traceability context, not invented upstream requirement IDs. This
review is not a maintainer signature and does not declare legacy firmware
noncompliant with requirements that did not exist at the inspected commit.

2. Findings and proposed disposition
------------------------------------

.. list-table:: Source findings
   :header-rows: 1
   :widths: 12 16 36 36

   * - ID
     - Severity
     - Observation
     - Proposed resolution (not implemented)
   * - ER-01
     - High
     - Clock/direction mode and software direction outputs; physical wiring,
       sign convention and encoder type are unknown.
     - Select verified profile C or Q; distinguish inferred vs measured sign.
   * - ER-02
     - High
     - QEI max position passed as 40; range 0..40 instead of cumulative counts;
       absolute angle uses unsigned raw position.
     - Full-width modulo counter with checked delta and signed extension.
   * - ER-03
     - High
     - PULSES_PER_REVOLUTION = 40 conflates raw PPR and effective wheel count.
     - Calibrate per side, provide explicit count/rev config; no fixed default.
   * - ER-04
     - High
     - ISR velocity counter is unsigned magnitude and position is a separate
       asynchronous read; independent getters need not represent one interval.
     - Timestamped coherent output with signed net mean velocity.
   * - ER-05
     - High
     - Nominal capture 500 ms vs controller task delay 150 ms; initial zeros
       indistinguishable from no sample, no age or status.
     - Approve actual-time sampling and NOT_READY first/early result.
   * - ER-06
     - High
     - Header defines file-local static volatile state; translation units each
       receive their own definitions. Global left/right functions have no
       explicit object lifecycle.
     - Pattern A, explicit instance state and fixed resource owners.
   * - ER-07
     - High
     - QEI/GPIO registers used without ready checks immediately after clock
       enable. Some GPIO readiness loops are unbounded.
     - Check each resource with bounded loop before access; fault on timeout.
   * - ER-08
     - High
     - QEI timer/interrupt enable occurs before position initialization and
       optional direction GPIO setup; prior pending flags not explicitly
       cleared in Init.
     - Disabled configuration sequence, clean origin, no timer ISR in proposal.
   * - ER-09
     - High
     - Legacy direction setter falls through to right for any non-left
       value, and reverse for any non-forward value.
     - Validate side and direction domains; reject invalid values without I/O.
   * - ER-10
     - High
     - No Deinit, ownership or error propagation; PD7 commit and shared
       port policy not specified; direction output initial latch not defined.
     - Owned lifecycle, cleanup progress, safe approved latch/mux and
       preservation of unrelated GPIO.
   * - ER-11
     - Critical if applicable
     - PF4 is a legacy output; LaunchPad SW1 can connect it to ground.
       The inspected hardware schematic has no net wiring.
     - Physical review and safe alternate allocation/isolation before
       allowing output drive. Do not connect to another driven output.
   * - ER-12
     - High
     - Code cannot detect disconnected encoder, wrong direction or physical
       standstill from command or zero pulses.
     - Make diagnostic limitations normative; use external interlock or
       measured feedback when required.
   * - ER-13
     - Medium
     - Vendor headers in public header; no host Encoder Makefile/coverage
       component found at inspected commit.
     - Separate vendor access and add mock/host/target verification.
   * - ER-14
     - High for integration
     - Controller calls are commented; both named tasks use same side_left
       argument. Encoder is not integrated into refactored Motor v0.3.
     - Fix in later Motor/task integration baseline; avoid scope expansion.

3. Decisions and release gates
------------------------------

.. list-table:: Open baseline decisions
   :header-rows: 1
   :widths: 12 43 45

   * - ID
     - Proposed decision
     - Closure evidence / owner action
   * - ED-01
     - Adopt Pattern A API, fixed side ownership, status table.
     - Maintainer approve contract/requirements; resolve any new API decisions.
   * - ED-02
     - Support only verified hardware profile(s) initially; prefer true
       quadrature if installed; preserve C if confirmed and safe.
     - HW-01, HW-02, HW-03, HW-06; choose side-by-side configuration;
       identify unsupported profile and test rejection.
   * - ED-03
     - Effective wheel counts/rev and raw sign mapping per side, no implicit 40.
     - HW-04 waveform and calibration record.
   * - ED-04
     - Actual-time polling using QEI position, no velocity timer/ISR;
       relative origin at first Sample, bounded modulo delta.
     - Maintainer approve API, timing/quantization trade-off and arithmetic
       limits; HW-05/HW-08 for target acceptance.
   * - ED-05
     - Clock configuration, edge rate, filter, sample gap and timestamp
       error budget.
     - Approved controller operating envelope and measured timing/edge rate.
   * - ED-06
     - GPIO readiness, protected PD7, safe direction output lifecycle,
       no shared-port reset, fault claim retained.
     - Hardware allocation and board electrical review; inspect installed
       TivaWare calls/errata; approve controlled fault recovery.
   * - ED-07
     - Inferred sign only with C; calibrated sign, no changes during pulses;
       external reversal/inhibit policy.
     - Approve conditions from HW-07; no assumption of standstill from Stop.
   * - ED-08
     - Requirement IDs, verification objectives, coverage targets and
       downstream traceability.
     - Approve candidate IDs; link actual upstream SRS IDs if created;
       allocate each test and acceptance baseline.
   * - ED-09
     - Root serialization and future Motor dependency/failure policy.
     - Approve Encoder call context now; revise Motor separately.
       No deployment until system integration and physical evidence pass.

Source-level review is complete for retrieved artifacts. Contract and
requirements are ready for maintainer review; baseline approval remains
OPEN. The recommended sequence is review decisions ED-01..ED-09,
update documents consistently, pin implementation baseline, run RV/UT,
run CT, complete HW checks and target verification, then integrate Motor.
Host characterization can proceed with labeled synthetic configuration;
do not claim acceptance while required decisions are unapproved.

4. Approval record (complete only by authorized reviewer)
---------------------------------------------------------

:Approved contract revision: TBD
:Approved requirements revision: TBD
:Selected hardware profile per side: TBD
:Effective counts/rev and direction mapping: TBD
:Approved timing/rate envelope: TBD
:Approver / date: TBD
:Waivers and deferred evidence: None approved

Any deferred requirement remains open. Do not convert deferred to PASS.
