.. _motor-driver-contract:

Motor Driver Contract
=====================

:Revision: 0.2
:Status: Proposed — pending interface and hardware review
:Scope: Littlebot firmware motor driver and L298N backend

Purpose
-------

Define the observable behavior of the motor driver and its TM4C123 backend.
The driver commands one L298N bridge per Motor instance. Closed-loop wheel
velocity control, encoder estimation and ROS communication are outside scope.

Interface and ownership
-----------------------

The public interface is intended to remain independent of TivaWare and FreeRTOS.
The backend owns its configured PWM output and two direction GPIO pins.
Operation-table dispatch remains the proposed interface mechanism. Exact C
symbols, types and error codes require reconciliation with the implementation.
Shared peripheral ownership must preserve other motor outputs.

Hardware architecture
---------------------

Each bridge uses its enable input for PWM and two GPIO inputs for direction.
For the TM4C123 backend, the direction pins must be addressable together by a
single masked GPIO write (normally on the same GPIO port). The enable signal
must be controllable by software; any module enable jumper must not override it.

Effort semantics
----------------

Let ``e`` denote the requested normalized effort and ``d`` the requested
normalized PWM duty cycle. For valid commands:

.. math::

   d = |e|, \qquad -1 \leq e \leq 1

.. list-table:: Command behavior
   :header-rows: 1
   :widths: 25 35 40

   * - Effort
     - Direction
     - Bridge behavior
   * - Positive
     - Configured forward
     - PWM duty equals effort magnitude
   * - Negative
     - Configured reverse
     - PWM duty equals effort magnitude
   * - Zero (including negative zero)
     - No direction change required
     - Disabled; coast; stored commands cleared
   * - NaN, infinity or outside range
     - No unsafe output change
     - Reject under the retained invalid-command requirement

Requested duty is distinct from realized hardware duty, which depends on PWM
resolution and the backend's documented quantization policy. Endpoint behavior
at full duty must be verified against the PWM backend.

Direction transition and stopping
---------------------------------

The following ordering expresses the contract for a direction change:

#. Disable the allocated PWM output.
#. Update both direction inputs with one masked GPIO operation, subject to the
   system reversal protection policy.
#. Apply the requested duty and enable actuation only when that policy permits.

The exact timing and any additional current or speed conditions are defined by
the system reversal protection policy, not by this contract. No fixed dead time
is assumed. A stop disables the bridge and clears stored effort and duty. It
need not change direction pins. Coast is the default; active braking is not
specified here. A disabled L298N bridge is not a guarantee that the wheel has
physically stopped.

Lifecycle and concurrency
-------------------------

Successful initialization enters a disabled, ready state. Nonzero effort may
enter a driving state only after initialization. Stop returns to the disabled
state. Deinitialization disables the bridge before releasing ownership.
Backend failures require reporting and an attempt to establish a non-driving
state. A failed disable operation must not be treated as proof of safe shutdown.
Caller serialization remains the proposed concurrency policy; shared resource
access must also be coordinated where necessary.

Contract requirements
---------------------

The following 16 requirements are supplied by the project owner. Their
identifiers and normative wording are preserved.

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

The driver SHALL accept finite normalized effort commands in [-1, 1].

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

The following previous contract requirements remain proposed and are not
superseded by the supplied requirements. Their identifiers are retained to
avoid silently breaking existing verification references.

.. _motor-req-002:

MOT-REQ-002 — Invalid arguments
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The motor driver shall reject invalid arguments without unsafe output changes.

.. _motor-req-003:

MOT-REQ-003 — Dispatch
~~~~~~~~~~~~~~~~~~~~~~

The motor driver shall dispatch supported operations to the configured backend and propagate its result.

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

The motor driver shall report backend failures and attempt to establish a non-driving state.

.. _motor-req-011:

MOT-REQ-011 — Lifecycle
~~~~~~~~~~~~~~~~~~~~~~~

The motor driver shall reject drive commands outside the initialized lifecycle.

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

The motor driver shall handle partial initialization failure without leaving active drive enabled.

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

Open design decisions
---------------------

* Confirm API signatures, error codes and stored-command semantics on failure.
* Define and reference the approved system reversal protection policy.
* Confirm GPIO port and pin allocation, polarity and PWM frequency.
* Define PWM quantization tolerance and full-duty behavior.
* Confirm resource ownership, partial initialization rollback and recovery.
* Confirm concurrency and repeated initialization/deinitialization semantics.
* Map contract identifiers to approved system and software requirements.

Verification status
-------------------

See :ref:`motor-verification-plan` and :ref:`motor-traceability-matrix`.
These companion documents require revision to cover the new identifiers and
acceptance criteria. No verification results are asserted by this contract.
