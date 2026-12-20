.. _motor-baseline-review:

Motor Requirements Baseline Review
==================================

:Revision: 0.1
:Review disposition: Approval blocked; conditional development release recommended
:Scope: Motor Driver Contract v0.2, Pattern A TM4C123/L298N driver
:Intended path: docs/verification/motor/baseline_review.rst

Purpose and configuration reviewed
----------------------------------

This is a document and source-level requirements review, not an execution
report or a formal signature on behalf of the project maintainer. It records
the reviewed artifacts, identifies differences between requirements and
implementation, proposes concrete baseline decisions, and defines the
conditions under which the baseline may be approved. The 16 owner-supplied
requirements and nine retained supplementary requirements are not silently
edited or deleted. The six superseded legacy identifiers remain historical.

The firmware artifacts were read from NestorDP/littlebot_firmware, branch
refactoring_oop_emulation. The listed Git blob identifiers identify individual
files, not a common verified commit. Pin a common commit before acceptance
and repeat this review if any source changes. The reviewed revised plan is
the saved 40-objective draft, not the older repository plan.

.. list-table:: Source baseline
   :header-rows: 1
   :widths: 23 44 33

   * - Artifact
     - Path
     - Blob/revision
   * - Motor contract v0.2
     - docs/architecture/motor_driver_contract.rst
     - 78808a15495af15f15a3b162be106cd14990f1ef
   * - Motor public header
     - include/littlebot_hal/hardware_driver/motor_tm4c123_tivaware.h
     - b791b44f4e6e52bf592db208f5ab207945f006c7
   * - Motor source
     - src/littlebot_hal/hardware_driver/motor_tm4c123_tivaware.c
     - 246d31bddc19cf035e98fe09fe27aacd590ab2ed
   * - PWM contract v0.2
     - docs/architecture/pwm_driver_contract.rst
     - bafbd6df735f7413b3eb544bf18895e0605eb2c1
   * - PWM source
     - src/littlebot_hal/hardware_driver/pwm_tm4c123_tivaware.c
     - b04e9173dc4237d5d7dc2257054e4693415391f5
   * - C abstraction standard
     - docs/architecture/c_abstraction_standard.rst
     - c702d6b135cf7f13a09dc986c65fed0080ae79ff
   * - Repository old matrix
     - docs/verification/motor/traceability_matrix.rst
     - 2deb2e23bc8a375b85eff58dbc9fbb3f3c7287ce
   * - Repository old plan
     - docs/verification/motor/verification_plan.rst
     - 127a078dcd0067f19de5d51e70911795290a48b7
   * - Repository old report
     - docs/verification/motor/verification_report.rst
     - ced721cea151d4ffa2a9888705a2f68dd72dd05e
   * - Workspace system requirements (main)
     - NestorDP/littlebot_workspace/docs/system/requirements.rst
     - 6b86f8e4fcf22554baeff79b98cf21cb0c9d66cb
   * - Revised 40-objective plan
     - docs/verification/motor/verification_plan.rst (saved draft, v0.1)
     - Library version 0; 77330 bytes


Review summary
--------------

The Motor implementation uses Pattern A as documented in its public header:
caller-allocated typed instance storage, a direct API, fixed MotorSide
allocation and a borrowed PWM dependency. This is consistent with the
abstraction standard's preference for conventional direct hardware-driver
APIs and the PWM composition-root ownership model.

However, the Motor contract still proposes operation-table dispatch;
MOT-REQ-003 therefore conflicts with the chosen architecture. The contract
also permits a stop to retain direction-pin levels, whereas the header
promises both LOW on successful Stop. The latter is more restrictive, not
a contradiction, but should be normative if relied upon by the tests.

The current implementation rejects opposite nonzero efforts without hardware
changes. This is logical reversal rejection, not physical reversal protection.
The external reactivation policy remains unspecified. Source inspection cannot
demonstrate output voltage levels, pulse timing, motor-current limits or
the correct physical wiring of the L298N module.

No runtime test, build, sanitizer run, waveform measurement, hardware audit
or MISRA certification was performed in this review.

Exact API and software assumptions
----------------------------------

The following observations are supported by the inspected header/source.
Proposed normative wording is given in the subsequent decision register.

.. list-table:: Public operations
   :header-rows: 1
   :widths: 30 70

   * - Operation
     - Arguments and successful result
   * - MotorTm4c123_Init
     - MotorTm4c123 *self, const MotorTm4c123Config *config; copy configuration fields,
       borrow initialized PWM, claim side, store zero effort, initialize in coast state.
   * - MotorTm4c123_SetEffort
     - MotorTm4c123 *self, float effort; accept finite signed command under
       lifecycle/reversal preconditions, use magnitude for PWM.
   * - MotorTm4c123_GetEffort
     - const MotorTm4c123 *self, float *effort; return last successfully accepted effort,
       only write on success.
   * - MotorTm4c123_Stop
     - MotorTm4c123 *self; disable allocated channel, both direction bits LOW, clear duty
       and effort; idempotent for valid initialized instance.
   * - MotorTm4c123_Deinit
     - MotorTm4c123 *self; perform Stop and release own side/reset instance only on
       success, never stop shared PWM.

.. list-table:: Observed status and precedence
   :header-rows: 1
   :widths: 28 72

   * - Operation
     - Ordered checks / outcomes
   * - Init
     - INVALID_ARGUMENT (null self/config/pwm or invalid side), ALREADY_INITIALIZED, BUSY
       (side owned), PWM (borrowed GetDutyCycle rejected), IO (GPIO readiness timeout),
       PWM (disable or zero-duty request rejected), OK.
   * - SetEffort
     - INVALID_ARGUMENT (null self or invalid effort), NOT_INITIALIZED, REVERSAL_REQUIRED
       (opposite nonzero), then zero/effort branch; IO or PWM for detected dependency
       error, OK.
   * - GetEffort
     - INVALID_ARGUMENT (null self/output), NOT_INITIALIZED, OK. Output storage unchanged
       on error.
   * - Stop, Deinit
     - INVALID_ARGUMENT (null self), NOT_INITIALIZED, then stop sequence: PWM (disable
       failure), IO (GPIO unavailable), PWM (clear duty failure), OK.
   * - Status prefix
     - ``MOTOR_TM4C123_ERROR_`` for errors; MOTOR_TM4C123_OK for success. PWM status detail is
       collapsed to ERROR_PWM; no separate status forwarding or vendor fault detection
       implied.

.. list-table:: Source-level allocation, not as-built wiring
   :header-rows: 1
   :widths: 15 23 27 35

   * - Side
     - Direction pins
     - PWM association
     - Forward / reverse / coast
   * - LEFT
     - PD2, PD3
     - CHANNEL_2; PB4 per PWM contract
     - PD3 / PD2 / both LOW
   * - RIGHT
     - PE2, PE3
     - CHANNEL_3; PB5 per PWM contract
     - PE3 / PE2 / both LOW

For each row, forward means bit 3 HIGH and bit 2 LOW; reverse means bit 2 HIGH and bit 3
LOW. These are logical board-specific mappings read from motor_hardware, not a claim
about actual wheel orientation. Verify wiring, pin configuration, reset/inhibit, L298N
enable routing and physical polarity in P07 before accepting target evidence.

Detailed review findings
------------------------

.. list-table:: Findings and required disposition
   :header-rows: 1
   :widths: 8 13 18 30 31

   * - ID
     - Severity/type
     - Affected source/requirement
     - Observation
     - Required disposition
   * - BR-01
     - High; contract conflict
     - Interface and ownership section; MOT-REQ-003
     - Operation-table dispatch is proposed but header/source implement direct Pattern A
       and vendor-independent declarations. No generic Motor ops table exists.
     - Approve replacing MOT-REQ-003 wording with an explicit direct API and
       status-mapping clause or formally supersede it using a new approved ID. Keep old
       identifier traceable; do not mark it PASS.
   * - BR-02
     - High; missing qualification
     - MOTOR-EFF-001; MOT-REQ-002/005/011
     - SetEffort rejects finite in-range commands if uninitialized or direct reversal.
       Header does not enumerate full precedence.
     - Qualify acceptance by lifecycle and direction preconditions; approve exact status
       table and reject-side-effect rules. Test signed zeros, NaN, infinities and adjacent
       floats.
   * - BR-03
     - Critical; functional gap
     - MOT-REQ-010; ApplyEffort
     - If SysCtlPeripheralReady is false, function returns IO without attempting PWM
       disable, including when previously driving. A same-direction PWM call failure
       likewise returns error without a general inhibit attempt.
     - Resolve failure algorithm and recovery contract before baseline: require attempt at
       non-driving state using reachable operations, report outcome and require external
       inhibit if not established. Exercise UT-003/012. Source change is likely required;
       no claim that error means safe.
   * - BR-04
     - High; partial-state gap
     - MOT-REQ-010; ApplyStop/ApplyEffort
     - Effort updates only on complete success. Disable or GPIO change may already have
       occurred before a later failure; GetEffort can legitimately report an old command,
       not actual actuation.
     - Define post-failure state as last accepted command plus potentially indeterminate
       output, not an ordinary stopped state. Until safe recovery, caller must inhibit
       unauthorized actuation. Decide fault latch vs enforced external guard; test each
       stage.
   * - BR-05
     - High; init contract gap
     - MOT-REQ-015; PrepareMotorHardware
     - First checks GetDutyCycle, then enables/waits GPIO, then disables PWM, clears duty
       and configures pins. Readback does not prove channel inactivity. Readiness timeout
       occurs before disable; failure can leave prior electrical state unknown if
       preconditions were violated.
     - Require initialized root PWM and exclusively allocated, already inactive channel
       before Motor Init. Review incomplete Init cleanup and failure inhibit, avoid
       release/reassignment when safety is uncertain. Explicitly verify safe preconditions
       before powered integration.
   * - BR-06
     - Medium; specification precision
     - MOTOR-STOP-001/002/003; header Stop
     - Contract says direction pins need not change, whereas implementation and header
       clear both LOW and duty/effort after successful disable.
     - Adopt exact successful Stop semantics (disable, both direction bits LOW, duty zero,
       effort zero). On error do not assert those postconditions. Repeated Stop allowed
       only within initialized lifecycle.
   * - BR-07
     - High; lifecycle gap
     - MOTOR-CFG-001; MOT-REQ-004/013; motor_owners
     - Static owner array keyed by fixed MotorSide prevents duplicate side. Root owns PWM;
       Motor accepts a pointer and validates with GetDutyCycle. It does not independently
       arbitrate arbitrary GPIO conflicts.
     - Document fixed mapping, root coordination and that channel conflicts reduce to
       duplicate side. Do not invent arbitrary GPIO config tests; verify allocation table
       and BUSY behavior.
   * - BR-08
     - High; system policy
     - MOTOR-DIR-005; SetEffort
     - Direct opposite signs rejected; a successful zero followed by opposite effort is
       allowed by software. This cannot establish rotor standstill or acceptable current.
     - Approve logical rule and defer physical reactivation/current policy to
       IT-MOTOR-007. Restrict powered testing until approved protection/setup. No fixed
       delay inferred.
   * - BR-09
     - High; system policy
     - Header warnings; PWM-CON-001 through 005
     - Motor and PWM are not thread-safe. Global ownership and direction/PWM sequences
       require complete-operation serialization, not merely per-channel locks.
     - Specify root ownership and caller serialization across both Motor instances and all
       shared PWM access; no ISR use. Keep IT-MOTOR-008 deferred until actual FreeRTOS
       model and stress limits approved.
   * - BR-10
     - Medium; testability
     - PWM contract v0.2; real PWM channel operations
     - GetDutyCycle, SetDutyCycle, EnableChannel and DisableChannel currently return only
       OK, INVALID_ARGUMENT or NOT_INITIALIZED. Vendor GPIO operations are void.
     - Unit-test defensive branches by labeled synthetic dependency failures, not as
       production hardware faults. CT exercises reachable production API failures and GPIO
       readiness only; unsupported errors require explicit rationale.
   * - BR-11
     - High; hardware confirmation
     - MOTOR-CFG-002/003; MOTOR-DIR-003/004; init/stop
     - Source direction writes use port masks; logical disable precedes direction changes
       on successful paths. Actual enable level and transient timing are not established
       by source or mocks.
     - Confirm board/module wiring, actual clock and electrical stop/start ordering at
       Stage A. Record measurement limits and approve target criteria. No hardware pass
       claimed.
   * - BR-12
     - Medium; traceability gap
     - Repository legacy plan/matrix/report; upstream workspace requirements
     - Repository uses MOT-UT/MOT-IT IDs; revised plan uses 40 RV/UT/CT/IT objectives.
       Workspace system requirements are high-level bullets without stable IDs.
     - Migrate plan, matrix, report and index consistently; keep old IDs as migration
       history. Map explicit upstream IDs when approved; no invented SRS IDs.
   * - BR-13
     - Medium; source assumption
     - IsValidEffort; ApplyEffort; PWM numerical model
     - Range comparisons reject NaN/infinity under ordinary C float semantics. Tiny
       nonzero accepted effort can quantize to inactive output while stored sign remains
       nonzero.
     - Adopt no Motor-side rounding; direction/reversal uses stored logical effort even if
       realized duty is zero. Validate compiler flags do not assume all inputs finite;
       verify real endpoint/quantization against PWM v0.2.
   * - BR-14
     - Medium; finite bound
     - WaitPeripheralReady; MOTOR_READY_TIMEOUT
     - Counter is 100000, with readiness evaluated before timeout and a final readiness
       read. Worst-case all-not-ready execution has 100002 readiness calls; this is not a
       real-time bound.
     - Specify finite polling and exact approved bound if timing matters; test readiness
       immediately, at boundary and never ready. Do not infer wall-clock time from poll
       count.

Proposed baseline decision register
-----------------------------------

P01-P12 are decision identifiers from the revised verification plan; they are not Motor
normative requirement IDs. The following proposed clauses are ready for maintainer
review. Documented source behavior is evidence of current design, not automatically a
normative decision. Approving the recommendations does not approve an uncorrected
implementation or target safety.

.. list-table:: Decision proposals and gates
   :header-rows: 1
   :widths: 9 20 34 22 15

   * - Decision
     - Recommendation
     - Proposed wording / required closure
     - Related objectives (examples)
     - State
   * - P01
     - Accept Pattern A
     - The Motor backend shall expose typed direct Init, SetEffort, GetEffort, Stop and
       Deinit functions without generic dispatch; caller owns storage; no dynamic
       allocation or TivaWare/FreeRTOS headers in public interface. Amend/supersede
       MOT-REQ-003 via controlled approval.
     - RV-MOTOR-001, RV-MOTOR-007
     - Owner decision pending; BR-01
   * - P02
     - Accept fixed exclusive allocation
     - One live owner per MotorSide; duplicate Init on same instance precedes busy check.
       Distinct fixed sides may share the initialized PWM root; Motors shall not
       deinitialize it or reconfigure other resources. Storage cannot move/copy/reset
       while active.
     - RV-MOTOR-002, UT-MOTOR-001, CT-MOTOR-008
     - Owner decision pending; BR-07
   * - P03
     - Accept explicit validation
     - Use operation-specific status precedence table; reject null/config/invalid
       side/range before lifecycle/ownership. Failed argument/reversal validation shall
       not change state, hardware, ownership or output storage. Arbitrary non-null invalid
       pointers are excluded C preconditions.
     - UT-MOTOR-002, UT-MOTOR-011
     - Owner decision pending; BR-02
   * - P04
     - Accept command model
     - Finite effort in [-1,1] under lifecycle/reversal preconditions; requested D=abs(e);
       both signed zeros coast; retain logical stored sign for tiny accepted effort even
       if quantized inactive. Use PWM v0.2 numerical model, no duplicate quantizer.
     - UT-MOTOR-004, UT-MOTOR-011, CT-MOTOR-009
     - Owner decision pending; BR-13
   * - P05
     - Accept logical stop/reversal
     - Both direction bits LOW on successful Stop; disable before direction changes; clear
       stored PWM duty and effort. Direct opposite nonzero command returns
       REVERSAL_REQUIRED without effects; zero or Stop precedes new opposite sign, but
       only subject to independent system safety policy.
     - UT-MOTOR-006, UT-MOTOR-007, IT-MOTOR-006
     - Owner decision pending; BR-06/08
   * - P06
     - Blocked; resolve fault policy
     - For detected dependency faults, define safe attempt, retained ownership, last
       accepted command, inhibit and recovery. If safe state cannot be established,
       externally inhibit and forbid further normal commands until recovery. Require
       initially inactive borrowed channel and clarify failed Init ownership. Fix or
       formally resolve BR-03/04/05. Approve readiness bound.
     - UT-MOTOR-003, UT-MOTOR-009, UT-MOTOR-012, UT-MOTOR-013, CT-MOTOR-006
     - Blocking source/policy work
   * - P07
     - Source allocation confirmed; physical pending
     - Adopt source allocation table as candidate board configuration; board review must
       establish actual pin mux, L298N enable wiring/polarity, PWM clock and permissible
       operating frequency. Physical mapping is not approved here.
     - RV-MOTOR-004, IT-MOTOR-001, IT-MOTOR-002, IT-MOTOR-009
     - Hardware review pending; BR-11
   * - P08
     - Electrical ordering proposed; timing pending
     - Gate before direction changes and before clearing stop state; set duty before
       re-enable. For measured steady state use PWM contract v0.2; approve transient,
       minimum detectable pulse and uncertainty criteria; no physical reversal dead time
       assumed.
     - UT-MOTOR-010, CT-MOTOR-007, IT-MOTOR-003, IT-MOTOR-006
     - Instrumentation/timing criteria pending
   * - P09
     - Accept lifecycle with failure qualification
     - Valid states U/I with logical stopped/forward/reverse substate; Init U to I,
       duplicate I rejected, operations U rejected; Stop is idempotent in I; successful
       Deinit releases side and resets instance; failed shutdown retains ownership.
       Failures may require external inhibit and recovery outside normal state matrix.
     - UT-MOTOR-009, UT-MOTOR-012, UT-MOTOR-014, CT-MOTOR-005
     - Owner decision pending; P06 prerequisite
   * - P10
     - Deferred physical reversal
     - System owner must approve protective conditions, motor/bridge limits, independent
       inhibit, and authorized procedure before powered reversal. No speed/current limits
       or timing invented. IT-MOTOR-007 remains open.
     - IT-MOTOR-007
     - Deferred; blocks full system acceptance
   * - P11
     - Deferred RTOS demonstration
     - Caller shall serialize complete Motor operations, all shared PWM access and root
       lifecycle; no ISR calls; quiesce users before Deinit. Actual FreeRTOS
       design/stress/latency criteria pending.
     - RV-MOTOR-002, IT-MOTOR-008
     - Deferred verification; design policy pending
   * - P12
     - Evidence thresholds proposed
     - Approve production line/branch targets (100% target, justified infeasible branches
       reviewed), static-analysis profile, evidence, regression and repeat counts.
       Distinguish source review, host behavior and actual physical evidence.
     - RV-MOTOR-003, RV-MOTOR-006, IT-MOTOR-010
     - Owner decision pending

Nominal lifecycle and failure rules proposed
--------------------------------------------

.. list-table:: Proposed state-operation matrix (valid arguments, root PWM valid)
   :header-rows: 1
   :widths: 24 36 40

   * - Operation
     - Uninitialized U
     - Initialized I
   * - Init
     - OK -> I stopped; failure -> U or externally inhibited pending recovery as approved
     - ALREADY_INITIALIZED, unchanged
   * - SetEffort
     - NOT_INITIALIZED
     - OK for permitted command; REVERSAL_REQUIRED for direct opposite sign; IO/PWM on
       observable dependency failure
   * - GetEffort
     - NOT_INITIALIZED; output unchanged
     - OK, last accepted command (not measured physical state)
   * - Stop
     - NOT_INITIALIZED
     - OK -> stopped; repeat allowed; failure -> recovery/inhibit policy
   * - Deinit
     - NOT_INITIALIZED
     - OK -> U, ownership released; failure -> ownership retained and recovery required

The table is a proposed contract amendment, not authorization to operate hardware. For a
direct reversal, current code leaves prior accepted effort and outputs unchanged. For
dependency errors after partial operations, output state may be indeterminate. Recovery
must not rely on GetEffort as proof of physical inactivity. A successful Stop expresses
the command-level postcondition, not a measured stationary rotor.

PWM numerical baseline
----------------------

PWM v0.2 defines supported even periods 4 to 131070 ticks and nearest realizable up/down
duty, ties toward larger duty. If L=P/2 and D=abs(e) is the exactly represented float
magnitude, Q=floor(L*D+0.5), Dq=Q/L, and the absolute duty-domain quantization error is
at most 1/P. For interior widths C=L-Q; endpoints use distinct handling. Use an
independent reference oracle and target measurements. The nominal P=25000, f=80 MHz
example gives 3.2 kHz, not a measured Motor operating frequency or approval of all
periods for the L298N.

Formal approval gate
--------------------


Approval shall be recorded by the project maintainer after:

* Pattern A and the MOT-REQ-003 disposition are approved in a controlled Motor
  contract revision; legacy anchors and mappings are retained.
* P01-P09 and P12 are closed for the claimed standalone scope, with particular
  attention to BR-03, BR-04 and BR-05. A hardware-verified claim additionally
  requires P07/P08 target evidence, not merely the source-level mapping.
* P10/P11 deferred obligations, owners and restrictions are explicitly accepted;
  no unrestricted powered/RTOS system acceptance until the corresponding
  IT objectives pass.
* The revised 40-objective plan, this review, matrix, and report template are
  synchronized to a common source configuration. The proposed plan's
  PWM v0.1 reference is updated to v0.2, and its Motor source/contract
  availability statements are replaced with current evidence.
* System/SRS IDs and any missing requirements for fault, ownership, API and
  serialization are allocated by the project owner; the upstream map is
  reviewed without silently inventing identifiers.

Document-only review disposition: architecture and nominal command model are
suitable as a conditional basis for writing mocks and host tests; formal Motor
requirements baseline is NOT APPROVED. The production fault handling gap
remains open. No test execution or safety authorization is implied.

Approval record (to be completed by maintainer)
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. list-table::
   :widths: 35 65

   * - Contract revision / common Git commit
     - Pending
   * - Decision log and requirement changes
     - Pending
   * - Blocking issues closed or formally dispositioned
     - Pending
   * - Deferred obligations and owners
     - Pending
   * - Maintainer / review date
     - Pending
   * - Formal disposition
     - NOT APPROVED

