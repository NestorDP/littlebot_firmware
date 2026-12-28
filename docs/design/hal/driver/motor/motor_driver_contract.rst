.. _motor-driver-contract:

Motor Driver Contract
=====================

:Revision: 0.4 (proposed documentation extension; retains accepted v0.3 direct-driver baseline)
:Status: v0.3 direct-driver software baseline retained; Encoder/adapter extension proposed; physical and system acceptance deferred
:Scope: Littlebot firmware motor driver and L298N backend
:Review: :ref:`motor-baseline-resolution`
:Requirements: :ref:`motor-requirements`
:Hardware: :ref:`motor-hardware-configuration`
:Design: :ref:`motor-design`

Purpose
-------

Define the observable behavior of the concrete TM4C123/L298N motor driver.
The direct typed MotorTm4c123 API remains Pattern A. The current source also
borrows an Encoder and supplies an adapter for the hardware-independent
Pattern B :ref:`motor-interface-contract`. The interface owns the generic
API, binding and dispatch; this driver owns concrete initialization, resource
ownership, actuation, feedback acquisition and recovery. Control laws, ROS
communication and system scheduling remain outside scope.

The accepted v0.3 direct-driver requirements and their identifiers remain
unchanged. Encoder and portable adapter behavior below is an explicit
proposed extension based on source inspection, not a retroactive assertion
that the extended implementation was accepted or verified.

The requirement statements and stable identifiers are in
:ref:`motor-requirements`. The fixed hardware allocation is in
:ref:`motor-hardware-configuration`. :ref:`motor-design` describes the
implementation decomposition and numerical reference. Together these
documents retain the v0.3 baseline and identify the proposed extension.

.. _motor-contract-ownership:

Direct backend API and ownership
--------------------------------

MotorTm4c123 uses Pattern A (direct, typed, stateful API). Its direct
operations do not dispatch through an operation table. The separate adapter
implements the Pattern B MotorDriver interface. The public declarations shall remain independent
of TivaWare and FreeRTOS. No heap allocation is required. The caller provides
zero-initialized instance storage, a readable nonoverlapping configuration,
and live borrowed PWM and (proposed extension) Encoder dependencies. Storage,
pointer identity and dependency lifetime
shall be retained while the side is owned, including after partial Init failure.
Application code shall not copy, reset or modify owned instances.

The root exclusively manages shared PWM initialization and deinitialization.
Motor owns only its fixed side, allocated PWM channel and two direction pins.
A second owner of the same side is rejected. The root guarantees the allocated
channel is inactive before Init and prevents physical actuation during startup,
fault response and controlled recovery. Motor does not access PWM instance
members, alter frequency, stop the generator or disable shared peripheral
clocks. A successful GetDutyCycle validates API access, not physical inactivity.

Hardware configuration
----------------------

Use the fixed logical resource allocation and bridge connections in
:ref:`motor-hardware-configuration`. That allocation is not an as-built
validation. Physical and system acceptance remains deferred.

.. _motor-contract-effort:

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

The PWM numerical reference and acceptance oracle are retained in
:ref:`motor-numerical-reference`.

.. _motor-contract-direction:

Direction transition and stopping
---------------------------------

The following ordering expresses the contract for a direction change:

#. Disable the allocated PWM output.
#. Update both direction inputs with one masked GPIO operation, subject to the
   system reversal protection policy.
#. Apply the requested duty and enable actuation only when that policy permits.

The exact timing and any additional current or speed conditions are defined by
the system reversal protection policy, not by this contract. No fixed dead time
is assumed. A successful Stop disables the allocated PWM channel, sets both
direction inputs LOW with one masked write, clears stored duty and effort.
Coast is the default; active braking is not specified here. A disabled
L298N bridge is not a guarantee that the wheel has physically stopped.

.. _motor-contract-concurrency:

Lifecycle and concurrency
-------------------------

The caller shall serialize complete Motor operations, including reads,
on both instances, all shared PWM and borrowed Encoder operations, and root lifecycle. Calls from
ISRs are prohibited. Users must be quiesced before deinitialization. The
software policy is normative; the actual FreeRTOS locking design and stress
evidence remain deferred to IT-MOTOR-008.

.. _motor-contract-api:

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

The v0.3 configuration contains a borrowed ``PwmTm4c123 *pwm`` and
``MotorSide side``; the current source adds a mandatory borrowed
``EncoderTm4c123 *encoder``. The configuration values are copied, not retained. The fields of
``MotorTm4c123`` are private in meaning, despite being public for
caller allocation. The first eight status enumerators retain their v0.2
values; ERROR_FAULTED was appended in v0.3. The proposed extension adds
ERROR_ENCODER, ERROR_NOT_READY, ERROR_DATA_LOSS, ERROR_UNSUPPORTED and
ERROR_DIRECTION_HINT_REQUIRED. Here and below status names omit the
``MOTOR_TM4C123_`` prefix.

.. list-table:: Normal and faulted lifecycle (v0.3 direct operations)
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
GetEffort only writes a caller output on success. The extension adds
feedback and hint preconditions for nonzero effort after the reversal check
as specified below. No return or stored
command represents measured motor motion or current.

.. _motor-contract-recovery:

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

.. _motor-contract-feedback:

Proposed Encoder and adapter extension
--------------------------------------

This section specifies the source-reviewed current behavior for approval;
the preceding v0.3 requirements continue to govern direct actuation.
See :ref:`motor-interface-contract` for the generic client-facing contract
and :ref:`motor-requirements` for proposed derived requirements.

Encoder dependency
~~~~~~~~~~~~~~~~~~

The root initializes an operational Encoder for the same physical side
and retains its lifetime. No direct sampling or hint change by other clients
while borrowed. Init validates pointers (including Encoder), side, fault,
initialized and side ownership in the established order. Before reservation,
call EncoderTm4c123_GetInfo: failure returns ERROR_ENCODER; a different side
returns ERROR_INVALID_ARGUMENT. Then validate PWM through GetDutyCycle.
Neither metadata nor duty readback proves electrical readiness or inactivity.
After reservation the existing quiescence policy applies.

The direct backend adds these operations::

    MotorTm4c123Status MotorTm4c123_Sample(
        MotorTm4c123 *self, uint64_t now_us, EncoderTm4c123Sample *sample);
    MotorTm4c123Status MotorTm4c123_SetDirectionHint(
        MotorTm4c123 *self, EncoderDirectionHint hint);

Use the Encoder contract for acquisition origin, allowable sample intervals,
count rate bounds, units and numerical model; the Motor does not duplicate
estimation. Valid Sample checks lifecycle, revalidates Encoder metadata,
then delegates the supplied monotonic timestamp. Publish a coherent sample
only on OK; set feedback_ready on successful acquisition. NOT_READY is
non-faulting and publishes nothing (the initial call may establish origin).
DATA_LOSS and other unexpected acquisition errors latch F and attempt the
same bounded quiescence; report DATA_LOSS or ENCODER respectively. Metadata
failure/mismatch after reservation also latches F with ERROR_ENCODER.

Feedback authorization and hints
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Nonzero effort after direct reversal validation requires operational
same-side Encoder metadata and a successful sample since Init or a changed
hint. Otherwise return ERROR_NOT_READY. In clock/direction mode the hint
must agree with the requested effort sign, else
ERROR_DIRECTION_HINT_REQUIRED; neither rejection mutates actuation.
Quadrature uses measured direction and requires no hint. The root enforces
actual freshness, maximum age/deadlines, sign calibration and independent
inhibit; feedback_ready is not a freshness clock or proof of standstill.
Zero effort and Stop do not require feedback readiness, change the hint,
or reset Encoder history. Faulted Stop remains prohibited.

SetDirectionHint validates FORWARD/REVERSE, then fault and ownership state
and Encoder metadata. Quadrature returns ERROR_UNSUPPORTED. Same hint
in clock/direction mode is OK without changing authorization (even with
nonzero commanded effort). Changed hint requires zero stored effort and
root-approved reversal/quiet phase inputs and sampling of the old interval;
nonzero effort yields ERROR_REVERSAL_REQUIRED. On successful changed hint
invalidate feedback_ready, require a new successful sample before nonzero
actuation. Unexpected dependency failure latches F with ERROR_ENCODER.
No automatic hint change in SetEffort or Stop. LatchFault clears feedback
authorization and keeps the first primary status. The inspected Deinit failure
path sets F without explicitly clearing feedback_ready; ordinary operations
remain prohibited. Review whether to clear the flag on every fault transition.

Deinit releases Motor resources on successful quiescence, not borrowed PWM
or Encoder ownership/lifecycle. The root must quiesce users and unbind all
portable views before backend Deinit. Controlled recovery requires independent
inhibit and restored necessary actuation dependencies; Encoder lifecycle
recovery is a separate root responsibility. No automatic reactivation.

.. _motor-contract-adapter:

TM4C123 adapter
~~~~~~~~~~~~~~~

The concrete adapter is declared in
``littlebot_hal/hardware_driver/motor_tm4c123_adapter.h``::

    MotorDriverStatus MotorTm4c123_BindDriver(
        MotorTm4c123 *self, MotorDriver *driver);

The adapter owns a static const MotorDriverOps table. BindDriver rejects
null pointers and validates the Motor through GetEffort before invoking
MotorDriver_Bind. A normal backend and valid unbound view are required;
binding performs no hardware Init or ownership acquisition. Backend
validation precedes view binding validation. The root owns stable lifetime
and prevents invalid/deinitialized or multiply controlled contexts. Generic
Unbind does not Stop or Deinit the Motor.

Forward the operations to the corresponding typed APIs. Convert the
Encoder sample field-by-field without unit conversion; only publish on OK.
Convert the direction hint to the named Encoder enum (do not cast numeric
values), and convert measured/inferred direction source to the named generic
enum. Typed statuses map to the portable status with the same suffix except
PWM -> ACTUATION and ENCODER -> FEEDBACK; unknown typed status -> IO.
No raw vendor status crosses the portable abstraction. The interface
status enum and output semantics are defined only in
:ref:`motor-interface-contract`.

Requirements and baseline disposition
-------------------------------------

See :ref:`motor-requirements` for the 16 project-owner requirements, nine
retained supplementary requirements, legacy identifier migration and
remaining verification gates. The original requirement labels, v0.3 software acceptance scope and 40
verification objective identifiers are unchanged. New feedback and adapter
requirements and their verification mappings remain proposed.

Verification is governed by :ref:`motor-verification-plan` and
:ref:`motor-traceability-matrix`. No physical verification or deployment
authorization is asserted by this documentation reorganization.
