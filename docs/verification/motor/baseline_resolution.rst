.. _motor-baseline-resolution:

Motor Requirements Baseline Resolution
======================================

:Revision: 0.3
:Date: 2026-12-20
:Disposition: Accepted for software requirements and host verification development
:Implementation acceptance: Pending full verification
:Target/system acceptance: Not approved

Scope of acceptance
-------------------

The project owner's request to resolve the blocking findings and approve the
baseline authorizes closing the software requirements decisions for the
TM4C123 Motor backend. This record establishes a scoped requirements baseline
for development and verification, not an independent safety certification,
physical-operating approval or a signed maintainer release. Confirm and commit
the revision in the repository before treating it as the controlled Git
baseline. The existing repository was read, not modified.

The original review, :ref:`motor-baseline-review`, is retained as historical
evidence. The candidate source and header accompanying this package are based
on the refactoring_oop_emulation branch, original Motor C Git blob
246d31bddc19cf035e98fe09fe27aacd590ab2ed and header blob
b791b44f4e6e52bf592db208f5ab207945f006c7. PWM contract v0.2 was reviewed;
its implementation and public API are not changed. The original Motor
contract v0.2 blob was 78808a15495af15f15a3b162be106cd14990f1ef.

Finding disposition
-------------------

.. list-table::
   :header-rows: 1
   :widths: 12 43 45

   * - Finding
     - Resolution
     - Remaining evidence / limitation
   * - BR-01
     - MOT-REQ-003 amended to direct Pattern A API and status mapping.
     - Software requirements resolved; RV-MOTOR-001/007 still not run.
   * - BR-02
     - Explicit acceptance preconditions, error precedence and no-mutation
       validation requirements.
     - Full argument matrix and endpoint tests pending.
   * - BR-03
     - Candidate attempts bounded quiescence after owned dependency errors,
       returns primary status and latches fault.
     - Focused host test passed; full UT/CT and physical inhibit pending.
   * - BR-04
     - Owned faulted state prevents normal commands; GetEffort does not
       return a potentially misleading old command during fault.
     - Focused host test passed; full failure matrix and caller integration pending.
   * - BR-05
     - Initial inactive channel/root precondition; reserve before mutation,
       disable/zero before GPIO, retain side after partial failure until
       controlled Deinit.
     - Focused host test passed; target startup and physical inhibit pending.
   * - BR-06
     - Normal Stop explicitly clears duty, effort and both direction bits
       following accepted disable.
     - Full UT and measured coast behavior pending.
   * - BR-07
     - Fixed side ownership, shared-root lifecycle and complete-operation
       serialization specified.
     - Full ownership and resource isolation tests pending.
   * - BR-08
     - Direct opposite-sign command rejected unchanged. Physical protection
       remains an independent system prerequisite.
     - IT-MOTOR-007 DEFERRED; no powered reversal authorization.
   * - BR-09
     - Caller serialization of both Motors, all PWM access and root lifetime;
       no ISR calls. No automatic driver-level lock added.
     - IT-MOTOR-008 DEFERRED; actual RTOS synchronization design pending.
   * - BR-10
     - Distinguish synthetic unit failures from reachable production status
       failures; do not fabricate status for void TivaWare calls.
     - Production CT and full regression pending.
   * - BR-11
     - Logical pin allocation and ordering accepted as source-level baseline.
     - As-built wiring, signal levels, clock and transient timing pending.
   * - BR-12
     - Contract, plan, matrix and report template aligned to 25 IDs and 40
       objectives; historical mappings retained.
     - Upstream stable SRS IDs and common integration commit pending.
   * - BR-13
     - Exact finite float domain, sign retention for tiny effort, PWM v0.2
       quantization model and no extra quantization selected.
     - Full quantization tests and compiler flag review pending.
   * - BR-14
     - Exact maximum of 100000 readiness queries replaces ambiguous polling
       behavior. No elapsed time claim.
     - Focused timeout test passed; boundary readiness cases pending.

Approved software decisions
---------------------------

The selected design is deliberately conservative: a dependency fault after
reservation retains ownership irrespective of whether cleanup succeeds.
A normal command shall not automatically clear a fault. Successful controlled
Deinit under independently established system inhibit is the sole release
path. A failed initial GetDutyCycle before reservation is different: no
owner or GPIO mutation is created; the root restores prerequisites under
inhibit before retry. Deinit after incomplete GPIO configuration disables
the channel and clears duty but does not touch unconfigured pins.

The implementation appends ERROR_FAULTED to the status enum (preserving
existing numeric values), and adds faulted and direction_configured fields
to caller-allocated storage. All consumers must be rebuilt; review
composition-root and task callers before integration. The caller must not
discard or reinitialize a faulted instance merely because Init returned
an error. It must preserve storage and borrowed PWM lifetime, handle
dependency errors by inhibiting actuation and run Deinit only under the
controlled recovery preconditions. No new runtime operation-table abstraction
or PWM driver modification is introduced.

.. list-table:: Decision disposition
   :header-rows: 1
   :widths: 15 45 40

   * - Decision
     - Accepted software baseline
     - Outstanding gate
   * - P01
     - Pattern A direct API
     - Formal static review
   * - P02
     - One owner per fixed side, shared PWM root
     - Full independent resource tests
   * - P03
     - Explicit argument/status precedence
     - Full boundary and validation tests
   * - P04
     - Signed normalized effort, PWM v0.2 oracle
     - Full numerical and hardware tests
   * - P05
     - Software direct rejection and coast state
     - Physical reversal policy separately required
   * - P06
     - Fault latch, primary status, bounded cleanup, retained ownership
     - System inhibit/recovery mechanism and full tests
   * - P07
     - Logical source configuration
     - As-built hardware review
   * - P08
     - Command ordering and PWM numerical reference
     - Measured timing, polarity and transient criteria
   * - P09
     - U/I/F lifecycle and controlled Deinit
     - Full lifecycle and caller tests
   * - P10
     - Software shall obey external reversal policy
     - Physical policy and IT-MOTOR-007 deferred
   * - P11
     - Complete-operation caller serialization, no ISR
     - FreeRTOS design and IT-MOTOR-008 deferred
   * - P12
     - 100% production line/branch coverage target, justified exclusions
     - Actual coverage, static analysis, formal SRS links and repeat counts

Focused candidate regression
-----------------------------

Executed locally using GCC 14.2.0, C11, strict warnings as errors,
AddressSanitizer and UndefinedBehaviorSanitizer against the real candidate
Motor C source with test-only PWM/GPIO/SysCtl doubles. Run:

.. code-block:: sh

   ASAN_OPTIONS=detect_leaks=0 tests/baseline_review/run.sh

Result: PASS (focused Motor baseline fault-policy regression). The first
attempt failed in the environment's LeakSanitizer runtime; leak detection
was disabled for the successful rerun. No leak-analysis claim is made.
The test checks:

* Invalid nonfinite input and direct reversal reject without mutation.
* GPIO unavailable while previously driving triggers disable and zero-duty
  attempt; GPIO is not written when unavailable.
* Active duty-update failure and enable failure latch the fault.
* Repeated disable failure preserves direction, prevents unsafe follow-up
  commands and retains ownership, even while the mock output remains active.
* Root validation failure before reservation leaves no owner; partial Init
  failures after reservation retain it (disable, duty clear, readiness).
* Readiness timeout is exactly 100000 calls.
* Recovery Deinit after a failed attempt retains ownership; success releases
  only the allocated side. Faulted GetEffort leaves output untouched.
* Peer PWM command and logical enable remain unchanged; nominal Stop and
  restart still work with both signs.

The harness is intentionally narrow and does not replace the planned
Unity infrastructure or production Motor-PWM integration. It asserts
command-level modeled output behavior, not physical electrical state.
No objective has been formally marked PASS from this focused regression.

Release and approval record
---------------------------

.. list-table::
   :widths: 36 64

   * - Requirements baseline
     - ACCEPTED FOR SOFTWARE DEVELOPMENT / HOST VERIFICATION (v0.3)
   * - Source candidate
     - Focused host regression PASS; full implementation acceptance pending
   * - Formal verification
     - 38 NOT RUN, 2 DEFERRED, 0 formal PASS
   * - Git integration
     - Not performed; review package, merge under configuration control
       and record common commit
   * - Target/system release
     - NOT APPROVED
   * - Remaining approval actions
     - Confirm physical configuration, independent inhibit, reversal policy,
       synchronization, measurements and all required verification evidence

Do not energize motors for fault or reversal testing on the basis of this
record. The independently enforced inhibit and recovery mechanism must be
designed and reviewed by the system owner; software cannot establish
physical safety when the dependency itself is unavailable. Keep hardware
verification isolated until the applicable target prerequisites are met.
