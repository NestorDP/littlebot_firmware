.. _pwm_traceability_matrix:

PWM Driver Requirements Traceability Matrix
===========================================

Purpose and baseline
--------------------

This matrix maps the 49 explicitly identified requirements in the PWM
Driver Contract, version 0.2, to proposed verification activities and
acceptance evidence. The contract was inspected at repository revision
``2a5af474335fd27aa5ba7af59dd5fd65fe5519b8``.

The initial activity identifiers in the contract are retained. RV-PWM-003,
RV-PWM-004 and RV-PWM-005 reflect the subsequent static review work.
Additional mappings and expanded test scopes are proposed and must be
reconciled with the verification plan before approval. The expected plan
path was not available at the inspected revision.

RV denotes static review, UT denotes host unit test, and IT denotes target
integration test. Activity references use abbreviated identifiers in the
matrix: RV001 means RV-PWM-001, UT001 means UT-PWM-001, and IT001 means
IT-PWM-001. All requirement identifiers carry the PWM- prefix.

This is a planning matrix, not evidence of compliance. Actual results,
source revisions, findings, corrective actions and deferred obligations
belong in the consolidated verification report. All requirements remain
pending final acceptance until their applicable evidence is reviewed.
Host substitutes cannot establish electrical waveform correctness.

Requirement mappings
--------------------

General
~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 20 25 20 35

   * - Requirement
     - Summary
     - Activities
     - Required evidence
   * - PWM-GEN-001
     - Typed instance pointer
     - RV001
     - Inspect public API and implementation.
   * - PWM-GEN-002
     - No dynamic allocation
     - RV001, RV003
     - Inspect allocation calls and dependencies.
   * - PWM-GEN-003
     - No FreeRTOS dependency
     - RV001, RV002, RV003
     - Inspect includes and build dependencies.
   * - PWM-GEN-004
     - No motor-specific behavior
     - RV001
     - Inspect API and implementation scope.
   * - PWM-GEN-005
     - No public TivaWare headers
     - RV001, RV003
     - Inspect and compile public header independently.
   * - PWM-GEN-006
     - Stable zero-initialized instance storage
     - RV001, RV002, IT005
     - Audit composition root storage and lifetime; no active copies.

Ownership
~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 20 25 20 35

   * - Requirement
     - Summary
     - Activities
     - Required evidence
   * - PWM-OWN-001
     - At most one owner
     - RV002, RV005, UT001, UT005
     - Verify ownership acquisition and release.
   * - PWM-OWN-002
     - Reject second owner without changes
     - RV005, UT001
     - Expect BUSY; compare state and hardware call log.
   * - PWM-OWN-003
     - Root lifecycle and allocated channels
     - RV001, RV002, IT005
     - Audit root and motor channel assignments.
   * - PWM-OWN-004
     - Coordinate shared resources
     - RV001, RV002, RV005, IT005
     - Audit clock and peripheral ownership; preserve unrelated resources.
   * - PWM-OWN-005
     - No external reconfiguration
     - RV001, RV002, IT005
     - Audit integrated firmware hardware access.

Initialization
~~~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 20 25 20 35

   * - Requirement
     - Summary
     - Activities
     - Required evidence
   * - PWM-INIT-001
     - Configure once and copy config
     - RV005, UT001
     - Verify call sequence, duplicate Init and config copy.
   * - PWM-INIT-002
     - Initially disabled with zero commands
     - UT001, IT001
     - Check state and both pins.
   * - PWM-INIT-003
     - Failure leaves uninitialized, safe rollback
     - RV005, UT003
     - Inject readiness and period readback failures; verify owner and retry.
   * - PWM-INIT-004
     - Bounded readiness wait
     - RV005, UT003
     - Count readiness polls and verify IO on timeout.
   * - PWM-INIT-005
     - No unintended startup pulses
     - RV004, IT001
     - Capture both pins during initialization.

Configuration
~~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 20 25 20 35

   * - Requirement
     - Summary
     - Activities
     - Required evidence
   * - PWM-CFG-001
     - Shared period
     - RV004, IT002
     - Verify shared generator and measure both periods.
   * - PWM-CFG-002
     - Reject unsupported periods before hardware access
     - RV004, UT002, IT002
     - Check even range 4..131070 and boundary cases.
   * - PWM-CFG-003
     - Immutable runtime configuration
     - RV004, UT004, UT005, IT002
     - Check no runtime clock/mode/period writes; measure stability.

Duty cycle
~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 20 25 20 35

   * - Requirement
     - Summary
     - Activities
     - Required evidence
   * - PWM-DUTY-001
     - Finite normalized commands
     - RV005, UT002
     - Check valid endpoints and interior floats.
   * - PWM-DUTY-002
     - Reject invalid duty without changes
     - RV005, UT002
     - Inject NaN, infinities and out-of-range values.
   * - PWM-DUTY-003
     - Other channel unaffected
     - RV004, UT004, IT003
     - Compare both software states and physical waveforms.
   * - PWM-DUTY-004
     - Store command; disabled remains inactive
     - UT004, IT003, IT004
     - Check stored command and disabled pin.
   * - PWM-DUTY-005
     - Return last accepted command
     - UT004
     - Compare returned command, not measured duty.
   * - PWM-DUTY-006
     - Zero and unity output semantics
     - RV004, IT002, IT004
     - Measure both endpoints and transitions.
   * - PWM-DUTY-007
     - Nearest realizable duty; ties upward
     - RV004, UT007, IT002, IT004
     - Compare quantized pulse widths, comparator values
       and measured steady-state waveforms against the
       numerical model defined in the driver contract.
   * - PWM-DUTY-008
     - Update by next complete period
     - RV004, IT002, IT004
     - Measure latency against current contract; revision pending.

Channel management
~~~~~~~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 20 25 20 35

   * - Requirement
     - Summary
     - Activities
     - Required evidence
   * - PWM-CH-001
     - Independent channel enable/disable
     - RV004, UT004, IT003
     - Check masks, states and waveforms.
   * - PWM-CH-002
     - No interruption of other channel
     - RV004, UT004, IT003, IT005
     - Check generator remains running and other waveform unchanged.
   * - PWM-CH-003
     - Idempotent enable/disable
     - UT004, UT005, IT004
     - Repeat operations; expect OK and no unintended transition.
   * - PWM-CH-004
     - Preserve and reapply stored command
     - UT004, IT003, IT004
     - Disable, change command, re-enable and measure.
   * - PWM-CH-005
     - Disabled output inactive
     - RV004, IT001, IT003, IT004
     - Measure low output regardless of stored duty.

Validation
~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 20 25 20 35

   * - Requirement
     - Summary
     - Activities
     - Required evidence
   * - PWM-VAL-001
     - Reject null instance
     - RV005, UT002
     - Exercise every public operation.
   * - PWM-VAL-002
     - Reject invalid channel before indexing
     - RV005, UT002
     - Test sentinel and invalid values; no hardware access.
   * - PWM-VAL-003
     - Require initialized instance
     - RV005, UT002, UT005
     - Exercise all non-Init operations before Init and after Deinit.
   * - PWM-VAL-004
     - Reject null config/output
     - RV005, UT002
     - Check Init and GetDutyCycle null arguments.
   * - PWM-VAL-005
     - Validation failure has no side effects
     - RV005, UT002
     - Compare state, output storage and hardware call log.
   * - PWM-VAL-006
     - Get writes only on success; valid storage
     - RV005, UT002, IT005
     - Check output sentinel on failure; audit caller storage preconditions.

Error handling
~~~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 20 25 20 35

   * - Requirement
     - Summary
     - Activities
     - Required evidence
   * - PWM-ERR-001
     - Detectable initialization failures return IO
     - RV005, UT003
     - Inject failures; distinguish software status from physical correctness.
   * - PWM-ERR-002
     - System inhibits actuation on unsafe rollback
     - RV002, RV005, IT005
     - Verify external inhibit and recovery before further use.

Deinitialization
~~~~~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 20 25 20 35

   * - Requirement
     - Summary
     - Activities
     - Required evidence
   * - PWM-DEINIT-001
     - Disable both before generator stop
     - RV005, UT005, IT001
     - Verify call order and pin states.
   * - PWM-DEINIT-002
     - Clear state and release ownership
     - RV005, UT005, IT001
     - Check reset state and ownership reuse.
   * - PWM-DEINIT-003
     - Preserve unrelated resources
     - RV005, UT005, IT001
     - Check masks, clock calls and unrelated pin state.
   * - PWM-DEINIT-004
     - Reinitialize; inactive until enable
     - RV005, UT005, IT001
     - Repeat lifecycle and observe pins.

Concurrency
~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 20 25 20 35

   * - Requirement
     - Summary
     - Activities
     - Required evidence
   * - PWM-CON-001
     - Serialize all accesses
     - RV002, IT005
     - Audit shared lock and exercise both tasks.
   * - PWM-CON-002
     - Exclusive lifecycle access
     - RV002, IT005
     - Audit startup/shutdown sequencing.
   * - PWM-CON-003
     - No RTOS objects created
     - RV002, RV003
     - Inspect source and dependencies.
   * - PWM-CON-004
     - No ISR calls
     - RV002, IT005
     - Audit integrated call sites.
   * - PWM-CON-005
     - Root initializes before tasks and quiesces before shutdown
     - RV002, IT005
     - Exercise startup and controlled shutdown.

Verification activity index
---------------------------

.. list-table::
   :header-rows: 1
   :widths: 25 75

   * - Activity
     - Scope
   * - RV-PWM-001
     - Architecture, interface and dependencies
   * - RV-PWM-002
     - Ownership, concurrency and integration obligations
   * - RV-PWM-003
     - Strict compilation and static analysis
   * - RV-PWM-004
     - Hardware configuration and numerical review
   * - RV-PWM-005
     - Error handling and resource management
   * - UT-PWM-001
     - Initialization and ownership
   * - UT-PWM-002
     - Validation and error precedence
   * - UT-PWM-003
     - Failure injection, rollback and retry
   * - UT-PWM-004
     - Channel state, duty storage and numerical quantization (expanded scope)
   * - UT-PWM-005
     - Lifecycle, idempotence and deinitialization
   * - IT-PWM-001
     - Startup, shutdown and inactive pin states
   * - IT-PWM-002
     - Period, duty, endpoints and update latency
   * - IT-PWM-003
     - Channel independence
   * - IT-PWM-004
     - Transitions and update latency
   * - IT-PWM-005
     - Integrated lifecycle, concurrency and fault recovery (expanded scope)

Open traceability decisions
---------------------------

* RV-PWM-004: resolve synchronization and stale waveform findings
  SR-PWM-024 and SR-PWM-027; investigate proposed SR-PWM-030.
  PWM-DUTY-007 and PWM-DUTY-008 remain subject to this work.
* SR-PWM-026: retain double precision; track performance characterization
  separately as a deferred obligation, not as a failed quantization test.
* RV-PWM-005: complete rollback, timeout and resource review; extend
  failure injection to period readback and failed shutdown as appropriate.
* PWM-ERR-002 and caller-side ownership/concurrency requirements require
  system integration evidence, including an external motor inhibit policy.
* Reconcile proposed activity scopes with the verification plan and
  update the matrix whenever the contract changes.

Acceptance
----------

Every requirement shall have applicable verification evidence or an
explicitly approved disposition. Deferred obligations are not passes.
Record results and evidence in the verification report; do not infer
compliance from mapping coverage alone.
