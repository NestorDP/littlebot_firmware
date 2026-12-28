.. _motor-interface-verification-plan:

Motor Interface and Adapter Verification Plan
=============================================

:Revision: 0.1
:Status: Planned; no execution or acceptance claimed

This companion plan maps the proposed MD, MOTOR-FB and MOTOR-ADP
requirements. Existing v0.3 Motor verification plans, reports, baseline
review and 40 objective IDs remain unchanged; this plan is not a
replacement for them. See :ref:`motor-interface-requirements` and
:ref:`motor-requirements` for forward traceability. Generic UT cases use
production interface C and deterministic mock contexts; CT cases exercise
the concrete adapter/driver and relevant production dependencies with
hardware substitutes. Physical target verification and integration
acceptance remain separate, including IT-MOTOR-007 and IT-MOTOR-008.

.. list-table::
   :header-rows: 1
   :widths: 19 22 59

   * - Objective
     - Activity
     - Stimulus / acceptance criterion
   * - RV-MD-001
     - Dependency/ABI review
     - Inspect portable header/source and build without TivaWare/RTOS; complete static table, no heap or retained output pointer.
   * - RV-MD-002
     - Integration review
     - Verify live/nonoverlapping storage, quiesce/unbind order, one control path, serialized usage, independent inhibit, clock/freshness and reversal policy.
   * - RV-MD-003
     - Verification review
     - Review requirement mapping, fresh fixtures, failure exit status, recorded revision, structural coverage, approved threshold/exclusions and evidence.
   * - UT-MD-001
     - Binding and independence
     - Bind two distinct mocks, duplicate Bind fails unchanged; unbind without dispatch, repeat unbind, rebind; check correct context and no hardware lifecycle callback.
   * - UT-MD-002
     - Validation precedence
     - All null inputs, each missing callback, malformed half-binding, unbound operations, invalid arguments combined with unbound/malformed; check status, no dispatch and unchanged output/binding.
   * - UT-MD-003
     - Effort boundaries
     - Test -1, +1, +/-0, tiny nonzero, out-of-range, NaN and infinities. Verify exact input and dispatch only for valid argument.
   * - UT-MD-004
     - Operation delegation
     - Validate successful Set/Get/Stop calls and exactly one callback on valid binding, unchanged context/other instance, no extra callbacks or implicit hint changes. Use a conforming mock; physical behavior tested separately.
   * - UT-MD-005
     - Failure/status propagation
     - Inject permitted backend statuses for operations including reversal, not ready, fault and data loss; verify unchanged view, no retry and output sentinel preserved despite mock writing temporary.
   * - UT-MD-006
     - Coherent sample
     - Verify all seven fields and direction provenance, monotonic timestamp forwarded unchanged, no invented sample on error, no output mutation; check successful GetEffort output.
   * - UT-MD-007
     - Hint validation
     - Test both named hints and invalid enum; unsupported backend returns UNSUPPORTED; no implicit actuation or sample publication.
   * - CT-MD-001
     - Adapter binding and mapping
     - Use real interface/adapter and typed backend or deterministic typed substitutes: binder rejects invalid or faulted/uninitialized backend, no lifecycle calls, all 14 typed status mappings and unknown status, context independence and unbind-before-Deinit.
   * - CT-MD-002
     - Dependency validation
     - Real Motor/PWM/Encoder with TivaWare substitutes; reject null/inactive/wrong-side Encoder before reservation and validate PWM; confirm borrow lifetime and incomplete-init recovery.
   * - CT-MD-003
     - Feedback and translation
     - Test first/early NOT_READY, valid sample, full field/units and inferred/measured conversion, output unchanged on failure; verify Encoder owns origin and numerical conversion.
   * - CT-MD-004
     - Authorization and effort
     - Nonzero rejected before successful sample; signed effort/reversal precedence and hint-mismatch status, coast unaffected by feedback readiness, peer independent, no unrequested actuation.
   * - CT-MD-005
     - Direction hint policy
     - C/Q variants, same hint idempotence, changed hint only with coast plus external prerequisites, reauthorization required, no implicit hint switch or history reset.
   * - CT-MD-006
     - Fatal feedback recovery
     - Inject metadata, acquisition and hint faults; verify FEEDBACK/DATA_LOSS mapping, no output publication, latched ownership, bounded quiescence, independent-inhibit integration review and controlled shutdown preserving peer.

Existing source-level test inventory
------------------------------------

The inspected interface test source is
``tests/unit/test_motor_driver_interface.c`` with four named Unity tests:
TestBindingAndIndependentDispatch, TestArgumentsAndNoDispatch,
TestOutputUnchangedAndStatusPropagation and TestUnboundAndIncompleteTables.
The component fixture ``tests/unit/fixtures/motor_encoder_cases.c`` has
tests for dependency validation, authorization, hint changes, feedback
loss, metadata failures, borrowing and fault handling. Review coverage of
the proposed objectives; do not assume existing functions fully implement
them or are passing. Makefile targets: test-motor-driver,
coverage-motor-driver and test-motor-encoder. The implementation-advertised
85 percent coverage threshold is not an approved new requirements target.
Record measured line/branch coverage with approved thresholds and exclusions.

Record the exact tested source/SDK, fixture, expectation, observed result,
status and evidence. Confirm actual Encoder profiles and timing, PWM/GPIO
and electrical actuation, physical reversal protection, independent inhibit
and RTOS serialization on target before powered acceptance. No hardware
test was performed as part of documentation creation.
