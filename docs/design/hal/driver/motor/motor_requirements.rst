.. _motor-requirements:

Motor Driver Requirements
=========================

:Revision: 0.4 (proposed extension; preserves v0.3 requirements)
:Status: Original v0.3 baseline accepted for host verification development; feedback/adapter extensions proposed; physical and system acceptance deferred
:Scope: Littlebot firmware motor driver and L298N backend
:Contract: :ref:`motor-driver-contract`
:Hardware: :ref:`motor-hardware-configuration`
:Design: :ref:`motor-design`
:Review: :ref:`motor-baseline-resolution`

Scope and traceability
----------------------

This document retains the 16 project-owner requirements and nine
supplementary requirements of the supplied v0.3 Motor Driver Contract.
All existing requirement identifiers and explicit Sphinx labels,
including the six superseded legacy identifiers, are preserved.

Observable behavior is defined in :ref:`motor-driver-contract`,
hardware allocation in :ref:`motor-hardware-configuration`, and
implementation decomposition and the numerical reference in
:ref:`motor-design`. The original v0.3 requirement text and identifiers remain canonical
for the concrete driver. The new interface requirements are separately proposed in
:ref:`motor-interface-requirements`; direct-driver validation, hardware-specific
mapping and recovery are distinct implementation obligations. The proposed
feedback/adapter requirements below extend the baseline and require approval.
Upstream SRS IDs remain pending.
See :ref:`motor-verification-plan` and :ref:`motor-traceability-matrix`.

Contract requirements
---------------------

The following 16 requirements are supplied by the project owner. Their
identifiers are preserved; revision 0.3 clarifies MOTOR-EFF-001 preconditions.

Hardware configuration
~~~~~~~~~~~~~~~~~~~~~~

.. _motor-cfg-001:

MOTOR-CFG-001
^^^^^^^^^^^^^

Each Motor instance SHALL control one L298N bridge.

.. _motor-cfg-002:

MOTOR-CFG-002
^^^^^^^^^^^^^

PWM actuation SHALL be applied to the bridge enable input.

.. _motor-cfg-003:

MOTOR-CFG-003
^^^^^^^^^^^^^

Direction SHALL be controlled through two GPIO outputs.

Effort command
~~~~~~~~~~~~~~

.. _motor-eff-001:

MOTOR-EFF-001
^^^^^^^^^^^^^

The driver SHALL accept finite normalized effort commands in [-1, 1]
subject to the lifecycle, direct reversal and system protection preconditions
defined in :ref:`motor-driver-contract`.

.. _motor-eff-002:

MOTOR-EFF-002
^^^^^^^^^^^^^

The requested PWM duty cycle SHALL correspond to the absolute effort magnitude.

Direction control
~~~~~~~~~~~~~~~~~

.. _motor-dir-001:

MOTOR-DIR-001
^^^^^^^^^^^^^

Positive effort SHALL select the configured forward direction.

.. _motor-dir-002:

MOTOR-DIR-002
^^^^^^^^^^^^^

Negative effort SHALL select the configured reverse direction.

.. _motor-dir-003:

MOTOR-DIR-003
^^^^^^^^^^^^^

Both direction inputs SHALL be updated using a single masked GPIO operation.

.. _motor-dir-004:

MOTOR-DIR-004
^^^^^^^^^^^^^

The allocated PWM output SHALL be disabled before changing the direction inputs.

.. _motor-dir-005:

MOTOR-DIR-005
^^^^^^^^^^^^^

Opposite-direction actuation SHALL comply with the system reversal protection policy.

Stopping behavior
~~~~~~~~~~~~~~~~~

.. _motor-stop-001:

MOTOR-STOP-001
^^^^^^^^^^^^^^

Zero effort SHALL disable the corresponding bridge.

.. _motor-stop-002:

MOTOR-STOP-002
^^^^^^^^^^^^^^

The default stopping mode SHALL be coast.

.. _motor-stop-003:

MOTOR-STOP-003
^^^^^^^^^^^^^^

Stopping SHALL clear the stored effort and PWM duty command.

.. _motor-stop-004:

MOTOR-STOP-004
^^^^^^^^^^^^^^

Stopping one motor SHALL NOT interrupt the other motor.

Initialization
~~~~~~~~~~~~~~

.. _motor-init-001:

MOTOR-INIT-001
^^^^^^^^^^^^^^

Successful initialization SHALL leave the allocated bridge disabled.

Deinitialization
~~~~~~~~~~~~~~~~

.. _motor-deinit-001:

MOTOR-DEINIT-001
^^^^^^^^^^^^^^^^

Deinitialization SHALL disable the allocated bridge before releasing ownership.

Retained supplementary requirements
-----------------------------------

These nine retained identifiers are included in the scoped software baseline.
Revision 0.3 explicitly amends MOT-REQ-003, MOT-REQ-010 and MOT-REQ-015 and
clarifies MOT-REQ-002 and MOT-REQ-011. Original v0.2 wording remains in Git
history; the identifiers are retained for trace continuity.

.. _motor-req-002:

MOT-REQ-002 — Invalid arguments
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The motor driver SHALL reject invalid arguments without state, hardware,
ownership or caller-output changes, using the defined validation precedence.

.. _motor-req-003:

MOT-REQ-003 — Direct API and dependency status mapping
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The Motor driver SHALL expose the direct Pattern A operations specified
in :ref:`motor-contract-api` and map every detected PWM failure
to ERROR_PWM; GPIO readiness failures SHALL return ERROR_IO. No operation-table dispatch is required.
The original dispatch requirement is explicitly amended in this revision.

.. _motor-req-004:

MOT-REQ-004 — Instance isolation
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The motor driver shall keep independent instances and their configuration isolated.

.. _motor-req-005:

MOT-REQ-005 — Command range
~~~~~~~~~~~~~~~~~~~~~~~~~~~

The motor driver shall enforce the documented command range and reject out-of-range commands.

.. _motor-req-010:

MOT-REQ-010 — Backend failure
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The motor driver SHALL report observable dependency failures, attempt
quiescence as specified in :ref:`motor-contract-recovery`, latch faults after
resource reservation, retain ownership, and reject normal operations until
controlled Deinit succeeds.
The root SHALL independently inhibit actuation after dependency errors.

.. _motor-req-011:

MOT-REQ-011 — Lifecycle
~~~~~~~~~~~~~~~~~~~~~~~

The motor driver SHALL reject drive commands outside the normal initialized
lifecycle, including in the owned faulted state.

.. _motor-req-013:

MOT-REQ-013 — Resource ownership
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The motor driver shall avoid modifying resources not owned by the motor instance.

.. _motor-req-014:

MOT-REQ-014 — Command mapping
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The motor driver shall map valid drive magnitudes to PWM according to the documented scaling and rounding policy.

.. _motor-req-015:

MOT-REQ-015 — Startup failure
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The Motor driver SHALL require an initially inactive borrowed channel,
validate the dependency before reservation, reserve the side before
hardware mutation, and handle partial initialization failures using the
latched-fault and controlled recovery policy in :ref:`motor-contract-recovery`. The root SHALL
maintain independent inhibit whenever electrical inactivity cannot be established.

Legacy identifier migration
---------------------------

The following mapping identifies superseded requirements. It is a migration
aid, not evidence that existing verification cases satisfy the new contract.

.. list-table:: Legacy mapping
   :header-rows: 1

   * - Previous identifier
     - Replacement requirements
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

.. _motor-req-001:

``MOT-REQ-001`` is superseded; see the migration table above.

.. _motor-req-006:

``MOT-REQ-006`` is superseded; see the migration table above.

.. _motor-req-007:

``MOT-REQ-007`` is superseded; see the migration table above.

.. _motor-req-008:

``MOT-REQ-008`` is superseded; see the migration table above.

.. _motor-req-009:

``MOT-REQ-009`` is superseded; see the migration table above.

.. _motor-req-012:

``MOT-REQ-012`` is superseded; see the migration table above.

.. _motor-baseline-gates:

Baseline disposition and remaining gates
----------------------------------------

This revision resolves the software requirements decisions for development
and host verification. Neither requirement approval nor the focused host
regression is implementation, target, safety or system acceptance.

* P01-P06 and P09: software API, ownership, validation, effort, direction,
  stopping and fault/recovery semantics resolved in the accepted v0.3 baseline.
* P07/P08: logical source allocation, ordering and PWM numerical baseline
  defined; as-built wiring, clock, transient timing and measurement criteria
  require target review and evidence.
* P10: physical reversal protection and current characterization remain
  deferred to IT-MOTOR-007.
* P11: software serialization rule established; actual FreeRTOS mechanism
  and evidence remain deferred to IT-MOTOR-008.
* P12: production line/branch coverage goal 100%, subject to approved
  infeasible-branch justification; no coverage result is asserted. Formal
  upstream SRS identifiers are pending.

See :ref:`motor-verification-plan` and :ref:`motor-traceability-matrix`.
All 40 objective identifiers remain unchanged. No physical verification or
deployment authorization is asserted by this documentation set.


Proposed feedback and adapter requirements
------------------------------------------

New MOTOR-FB and MOTOR-ADP identifiers specialize the portable requirements
for the TM4C123 implementation. These are source-reviewed candidates,
not approved v0.3 requirements. The original 40 objectives remain unchanged;
new activities in :ref:`motor-interface-verification-plan` supplement them.
The original baseline requires independent inhibit after dependency errors;
the extension explicitly includes fatal feedback errors.

.. list-table::
   :header-rows: 1
   :widths: 18 53 29

   * - ID
     - Requirement
     - Parent / related requirements and proposed verification
   * - MOTOR-FB-001
     - The driver shall require an operational borrowed Encoder of the same physical side, validate metadata before side reservation and retain its stable lifetime under root control; it shall not initialize or deinitialize the borrowed Encoder.
     - MOT-REQ-015, MD-LIFE-001; CT-MD-002
   * - MOTOR-FB-002
     - Sample shall validate the backend lifecycle and same-side metadata, delegate the supplied monotonic timestamp and publish the coherent Encoder sample only on OK; NOT_READY shall not latch a Motor fault or publish a sample.
     - MD-FB-001, MD-ERR-002; CT-MD-003
   * - MOTOR-FB-003
     - Nonzero effort shall require a successful sample since Init or changed hint and matching hint in clock/direction mode after reversal validation; lack of authorization or mismatched hint shall be rejected without actuation mutation. Root shall enforce actual freshness and inhibit policy.
     - MOTOR-EFF-001, MOTOR-DIR-005, MD-CTL-001; CT-MD-004
   * - MOTOR-FB-004
     - A changed clock/direction hint shall require coast command and root-approved quiet inputs and sampled old interval; on success invalidate feedback authorization. Same hint is idempotent; quadrature shall report UNSUPPORTED. Stop and SetEffort shall not change hints or reset Encoder history.
     - MOTOR-DIR-005, MD-FB-003; CT-MD-005
   * - MOTOR-FB-005
     - Fatal metadata/acquisition/hint errors shall latch F, clear feedback authorization and use bounded quiescence, retain ownership and preserve primary status (DATA_LOSS for acquisition loss, ENCODER for other fatal Encoder errors); require root inhibit and controlled Deinit.
     - MOT-REQ-010, MOT-REQ-011, MD-ERR-003; CT-MD-006
   * - MOTOR-ADP-001
     - BindDriver shall validate the typed backend through GetEffort before binding a complete immutable operations table and borrowed context, without initializing/deinitializing hardware or acquiring resources. Root shall quiesce and unbind before backend Deinit.
     - MD-LIFE-001, MD-LIFE-002, MD-LIFE-003; CT-MD-001
   * - MOTOR-ADP-002
     - The adapter shall forward all five portable callbacks to the corresponding typed operation and explicitly map statuses, hints and direction source; it shall preserve sample values and units, publish outputs only on OK and map unknown typed statuses to IO.
     - MD-API-001, MD-ERR-001, MD-ERR-002, MD-FB-002; CT-MD-001, CT-MD-003
