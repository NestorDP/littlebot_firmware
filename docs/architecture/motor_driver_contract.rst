.. _motor-driver-contract:

Motor Driver Contract
=====================

:Revision: 0.3
:Status: Requirements baseline accepted for host verification development; physical and system acceptance deferred
:Scope: Littlebot firmware motor driver and L298N backend
:Review: :ref:`motor-baseline-resolution`

Purpose
-------

Define the observable behavior of the motor driver and its TM4C123 backend.
The driver commands one L298N bridge per Motor instance. Closed-loop wheel
velocity control, encoder estimation and ROS communication are outside scope.

Interface and ownership
-----------------------

Motor uses Pattern A (direct, typed, stateful API). It does not dispatch
through an operation table. The public declarations shall remain independent
of TivaWare and FreeRTOS. No heap allocation is required. The caller provides
zero-initialized instance storage, a readable nonoverlapping configuration,
and a live borrowed PWM root. Storage, pointer identity and dependency lifetime
shall be retained while the side is owned, including after partial Init failure.
Application code shall not copy, reset or modify owned instances.

The root exclusively manages shared PWM initialization and deinitialization.
Motor owns only its fixed side, allocated PWM channel and two direction pins.
A second owner of the same side is rejected. The root guarantees the allocated
channel is inactive before Init and prevents physical actuation during startup,
fault response and controlled recovery. Motor does not access PWM instance
members, alter frequency, stop the generator or disable shared peripheral
clocks. A successful GetDutyCycle validates API access, not physical inactivity.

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
     - Both direction inputs LOW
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
is assumed. A successful Stop disables the allocated PWM channel, sets both direction
inputs LOW with one masked write, clears stored duty and effort. Coast is the default; active braking is not
specified here. A disabled L298N bridge is not a guarantee that the wheel has
physically stopped.

Lifecycle and concurrency
-------------------------

The caller shall serialize complete Motor operations, including reads,
on both instances, all shared PWM operations and root lifecycle. Calls from
ISRs are prohibited. Users must be quiesced before deinitialization. The
software policy is normative; the actual FreeRTOS locking design and stress
evidence remain deferred to IT-MOTOR-008.

Public API and lifecycle
------------------------

The direct functions are declared in
``littlebot_hal/hardware_driver/motor_tm4c123_tivaware.h``:

.. code-block:: c

   MotorTm4c123Status MotorTm4c123_Init(
       MotorTm4c123 *self, const MotorTm4c123Config *config);
   MotorTm4c123Status MotorTm4c123_SetEffort(
       MotorTm4c123 *self, float effort);
   MotorTm4c123Status MotorTm4c123_GetEffort(
       const MotorTm4c123 *self, float *effort);
   MotorTm4c123Status MotorTm4c123_Stop(MotorTm4c123 *self);
   MotorTm4c123Status MotorTm4c123_Deinit(MotorTm4c123 *self);

The configuration contains a borrowed ``PwmTm4c123 *pwm`` and
``MotorSide side``; it is copied, not retained. The fields of
``MotorTm4c123`` are private in meaning, despite being public for
caller allocation. The first eight status enumerators retain their v0.2
values; ERROR_FAULTED is appended. Here and below status names omit the
``MOTOR_TM4C123_`` prefix.

.. list-table:: Fixed logical allocation (source-level baseline)
   :header-rows: 1

   * - Side
     - PWM
     - Direction pins
     - Forward/reverse/coast
   * - LEFT
     - CHANNEL_2; PB4
     - PD2, PD3
     - bit 3 HIGH / bit 2 HIGH / both LOW
   * - RIGHT
     - CHANNEL_3; PB5
     - PE2, PE3
     - bit 3 HIGH / bit 2 HIGH / both LOW

Forward and reverse each have the other direction bit LOW. This allocation
is the source-level baseline, not an as-built validation of wheel orientation,
pin mux, jumper, voltage, enable polarity or actual wiring. Target review
shall resolve those details before powered operation.

.. list-table:: Normal and faulted lifecycle
   :header-rows: 1
   :widths: 25 25 25 25

   * - Operation (valid arguments)
     - U: unowned
     - I: initialized, normal
     - F: owned, faulted
   * - Init
     - OK to I; dependency error before reservation leaves U; later fault to F
     - ERROR_ALREADY_INITIALIZED
     - ERROR_FAULTED
   * - SetEffort
     - ERROR_NOT_INITIALIZED
     - OK or reversal rejection; IO/PWM fault to F
     - ERROR_FAULTED
   * - GetEffort
     - ERROR_NOT_INITIALIZED
     - OK, last accepted command
     - ERROR_FAULTED
   * - Stop
     - ERROR_NOT_INITIALIZED
     - OK (coast); IO/PWM fault to F
     - ERROR_FAULTED
   * - Deinit
     - ERROR_NOT_INITIALIZED
     - OK to U; IO/PWM fault to F
     - OK to U only under controlled recovery; failure remains F

Argument checks precede lifecycle checks. Null self, null required
configuration/dependency/output and invalid side/effort yield
ERROR_INVALID_ARGUMENT without mutation. Invalid arguments have priority
even for a faulted object. Valid Init checks fault, initialized state,
then side ownership (ERROR_BUSY) before any dependency access.
SetEffort checks fault, initialized state and then direct reversal.
A direct change between opposite nonzero commands returns
ERROR_REVERSAL_REQUIRED without hardware, state or ownership changes.
For tiny nonzero efforts that quantize to zero, the stored logical sign
remains nonzero; it is not treated as a stop. Signed zero is a Stop.
GetEffort only writes a caller output on success. No return or stored
command represents measured motor motion or current.

Dependency failures and recovery
--------------------------------

This section defines the required behavior for observable errors; it
does not imply vendor void operations can report electrical failures.

* Init validates the borrowed PWM using GetDutyCycle before ownership
  reservation. If it fails, return ERROR_PWM without claiming resources
  or touching hardware; the root must keep actuation inhibited and
  restore prerequisites before retry.
* Reserve the side before any hardware mutation. Disable the requested
  PWM channel and clear its duty before enabling/configuring the
  direction GPIO. Poll readiness at most 100000 times; a timeout returns
  ERROR_IO. Establish both direction pins LOW on success.
* On any detectable GPIO readiness or PWM dependency error after
  reservation in Init, SetEffort or Stop, latch F, retain ownership,
  return the original ERROR_IO or ERROR_PWM and make one bounded
  additional quiesce attempt. Do not mask the primary error. Do not
  perform additional EnableChannel calls during fault cleanup.
* A quiesce attempt first calls DisableChannel. If rejected, stop the
  attempt without direction writes or duty updates. If accepted, clear
  the configured direction pins only when GPIO is ready; do not access
  unconfigured GPIO. Request zero duty even if configured GPIO was
  unavailable. If both readiness and duty clearing fail, return the
  earlier ERROR_IO. Do not assert a safe electrical state on success.
* Any received IO/PWM error requires the system to independently inhibit
  physical actuation, retain owned storage, prevent subsequent normal
  commands and use controlled recovery. The latch remains set even when
  best-effort cleanup succeeds. The first failure status identifies the
  failed operation, not cleanup success or measured output state.
* Recovery is through Deinit, not Stop or a new command. The system
  shall have independently inhibited actuation, quiesced all users and
  restored dependency access before invoking it. Deinit attempts one
  quiesce sequence. On failure, keep the latch and side ownership; no
  retry loop or automatic release. On success release ownership and
  reset state. After incomplete Init, unconfigured direction GPIO is
  not touched, while disable and zero-duty are still required. The root
  retains inhibit through approved reinitialization and hardware checks.
* The peer motor, shared PWM configuration and unowned GPIO are never
  modified by Motor cleanup. System-level inhibit may independently
  affect both motors as necessary; the Motor backend shall not misuse
  the peer's channel to accomplish this.

No automatic reactivation, fixed dead time or assurance of rotor
standstill is provided here. For powered operation, an approved system
reversal and fault-inhibit policy is required. The implementation cannot
promise physical safety on loss of peripheral control; software calls
alone are not a substitute for independent protection.

Numerical reference
-------------------

The Motor forwards the absolute value of the accepted float without
further rounding. PWM contract v0.2 governs quantization and endpoints:
even period P in [4, 131070], L=P/2, Q=floor(L*d+0.5), realized duty Q/L
and absolute steady-state numerical error at most 1/P. Ties go toward the
larger duty. Use an independent oracle based on the actual float
representation and PWM update policy. Nominal clock/period configuration
and L298N-compatible frequency are target review items, not verified
operating limits.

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
defined in this contract.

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
above and map every detected PWM failure to ERROR_PWM; GPIO readiness
failures SHALL return ERROR_IO. No operation-table dispatch is required.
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
quiescence as specified, latch faults after resource reservation, retain
ownership, and reject normal operations until controlled Deinit succeeds.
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
latched-fault and controlled recovery policy above. The root SHALL maintain
independent inhibit whenever electrical inactivity cannot be established.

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

Baseline disposition and remaining gates
----------------------------------------

This revision resolves the software requirements decisions for development
and host verification. Neither requirement approval nor the focused host
regression is implementation, target, safety or system acceptance.

* P01-P06 and P09: software API, ownership, validation, effort, direction,
  stopping and fault/recovery semantics resolved in this revision.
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
deployment authorization is asserted by this contract.
