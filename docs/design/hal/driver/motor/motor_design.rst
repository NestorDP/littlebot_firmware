.. _motor-design:

Motor Driver Design
===================

:Revision: 0.4 (proposed documentation extension; v0.3 baseline retained)
:Status: v0.3 design retained; feedback/adapter source-reviewed extension proposed; not target acceptance
:Scope: Littlebot firmware motor driver and L298N backend
:Contract: :ref:`motor-driver-contract`
:Hardware: :ref:`motor-hardware-configuration`
:Requirements: :ref:`motor-requirements`

Purpose and scope
-----------------

Describe the implementation-oriented decomposition of the supplied
v0.3 Motor Driver Contract using Littlebot Pattern A: a direct typed,
stateful C module. The semantics and status rules in
:ref:`motor-driver-contract` take precedence over this descriptive design.

One Motor instance commands one L298N bridge. The current concrete driver
also acquires feedback through a borrowed same-side Encoder. A separate
adapter implements the platform-independent :ref:`motor-interface-design`.
Control laws and ROS communication are outside this driver. The extension
described below is proposed, not part of the accepted v0.3 direct baseline.
Source and header allocation for the backend::

   include/littlebot_hal/hardware_driver/motor_tm4c123_tivaware.h
   src/littlebot_hal/hardware_driver/motor_tm4c123_tivaware.c

The design retains the supplied contract and adds source-reviewed feedback
and adapter descriptions. No source code, header or test change is included.

Component decomposition and dependencies
----------------------------------------

The composition root owns the shared PWM driver lifecycle and allocates
each caller-owned Motor instance. Each Motor borrows the PWM instance,
uses its allocated channel and owns the corresponding direction GPIO.

::

   Composition root
       |-- shared PwmTm4c123 (root-owned lifecycle)
       |-- LEFT  MotorTm4c123 (borrows CHANNEL_2)
       +-- RIGHT MotorTm4c123 (borrows CHANNEL_3)

   Motor operation --> Motor instance --> allocated PWM channel
                                      +-> direction GPIO pair

No dynamic allocation or scheduler dependency is introduced. The direct
Pattern A backend does not use an operation table; the separate adapter
provides the Pattern B operations table. The actual public header remains independent of TivaWare
and FreeRTOS. Caller storage, pointer identity and the dependency
lifetime remain valid while ownership is retained. See
:ref:`motor-contract-ownership` and :ref:`motor-fixed-allocation`.

Logical instance state
----------------------

These are design responsibilities, not new public structure fields or
an ABI commitment.

.. list-table:: Logical state
   :header-rows: 1
   :widths: 32 68

   * - Responsibility
     - Purpose
   * - Copied configuration
     - Borrowed PwmTm4c123 pointer, MotorSide and (extension) Encoder pointer.
   * - Side ownership
     - Reject duplicate ownership; preserve instance address and lifetime.
   * - Stored effort
     - Last accepted logical command, not measured motion or current.
   * - Lifecycle and fault state
     - Distinguish U (unowned), I (normal initialized) and F (owned faulted).
   * - Feedback authorization (extension)
     - Track successful sample since Init or changed hint; cleared by LatchFault.
   * - Direction configuration progress
     - Avoid accesses to unconfigured GPIO during partial initialization
       failure or controlled recovery.

.. list-table:: Lifecycle transitions
   :header-rows: 1
   :widths: 22 49 29

   * - From
     - Event
     - To
   * - U
     - Successful Init
     - I
   * - U
     - Dependency rejection before reservation
     - U
   * - U (after claim)
     - Detectable post-reservation Init failure
     - F
   * - I
     - Detectable IO/PWM failure
     - F
   * - I
     - Successful Deinit
     - U
   * - F
     - Controlled Deinit succeeds
     - U
   * - F
     - Controlled Deinit fails
     - F

The normal and faulted operation matrix, rejection statuses and
validation precedence remain in :ref:`motor-contract-api`. Faulted
ownership prohibits ordinary operations, including Stop.

Initialization sequence
-----------------------

#. Validate arguments, lifecycle and side ownership in the contract's
   order.
#. For the extension first validate operational same-side Encoder metadata.
   Validate the borrowed PWM using GetDutyCycle before reservation.
   The root guarantees the initially inactive channel; readback alone
   does not show electrical inactivity.
#. Reserve the side; disable the assigned PWM channel and clear duty
   before enabling/configuring direction GPIO.
#. Poll readiness at most 100000 times and establish both direction
   pins LOW on successful configuration.
#. Establish normal initialized state. Post-reservation errors latch F,
   retain ownership and invoke the bounded additional quiescence attempt.

The primary status and partial-init cleanup are specified in
:ref:`motor-contract-recovery`.

Command mapping and direction sequencing
----------------------------------------

The logical command is a finite signed normalized effort. The Motor
forwards its absolute magnitude to PWM, with no extra rounding.
A direct change between opposite nonzero commands is rejected before
any state or hardware modification. Signed zero is Stop, whereas tiny
nonzero commands retain their logical sign even if PWM quantizes to zero.

On a permitted direction change, disable the channel, update both
direction bits in one masked operation, then apply requested duty and
enable only when the reversal policy permits. A successful Stop
establishes coast, clears the commanded duty and effort, and sets both
direction inputs LOW. Exact guarantees are in
:ref:`motor-contract-effort` and :ref:`motor-contract-direction`.

This decomposition does not establish any additional register write
sequence or fixed reversal delay beyond the contract.

.. _motor-numerical-reference:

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

Equivalently, with the actual accepted floating-point effort ``e``:

.. math::

   d=|e|,\qquad L=\frac{P}{2},\qquad Q=\lfloor Ld+0.5\rfloor

.. math::

   d_{\mathrm{realized}}=\frac{Q}{L},\qquad
   |d_{\mathrm{realized}}-d|\leq\frac{1}{P}

The PWM contract remains authoritative for realization and update
timing. This is a numerical acceptance oracle, not physical evidence
of frequency, transient behavior or bridge operation.

Fault recovery design
---------------------

The implementation decomposes failure handling into the primary
operation and a bounded quiescence operation. After a detected
post-reservation Init, SetEffort or Stop error, latch fault and retain
ownership. Preserve the primary IO/PWM error, even if the additional
cleanup succeeds.

Quiescence first disables the assigned PWM channel. If rejected, stop
without direction writes or duty updates. Otherwise clear configured
direction GPIO when ready and request zero duty even if configured GPIO
is unavailable. Never touch unconfigured GPIO; never call EnableChannel
during fault cleanup.

The root independently inhibits physical actuation, quiesces users and
restores dependencies. Controlled Deinit makes one quiescence attempt:
on success release ownership and reset state; on failure retain F.
No automatic reactivation, retry loop or rotor standstill is implied.

See :ref:`motor-contract-recovery` for the full error precedence, including
readiness vs duty-clearing errors and recovery after incomplete Init.

Encoder integration and portable adapter
----------------------------------------

The new design follows the existing typed Motor implementation, rather than
moving TivaWare, PWM or Encoder details into the portable interface.

.. code-block:: text

    Functionality / controller
               |
        MotorDriver view (Pattern B)
               |
        motor_tm4c123_adapter.c
               |
        MotorTm4c123 (Pattern A)
          /         |           \
     PWM root   direction GPIO   borrowed Encoder (same side)

The root allocates and initializes dependencies, and owns physical inhibit,
time acquisition, scheduling, freshness/timeout and reversal decisions. A
successful Motor Init does not bind a view. The adapter factory checks the
typed backend through GetEffort and binds a static table and the backend
address; the adapter neither constructs nor deinitializes it. Quiesce users,
unbind views, then perform controlled Motor Deinit; only then may the root
release its borrowed dependencies. Do not permit alternate direct calls to
bypass view serialization.

Adapter files::

   include/littlebot_hal/hardware_driver/motor_tm4c123_adapter.h
   src/littlebot_hal/hardware_driver/motor_tm4c123_adapter.c

ReadEncoderInfo validates operational metadata and matches physical side;
CheckFeedback revalidates metadata before nonzero actuation and checks the
authorization flag and clock/direction hint. Acquisition delegates to the
Encoder, which owns timestamp validation, relative origin, modular count
decoding and numerical conversion. A successful Sample sets feedback_ready;
a changed hint and LatchFault clear it. Failed Deinit sets F without explicitly
clearing the flag; F prevents normal operations. Review alignment if all fault
transitions must clear authorization. Non-faulting NOT_READY does not clear a
previous authorized sample; root still enforces age and cutoff. Fatal
feedback failures use the same bounded quiescence and independent inhibit
as actuation faults. No failure publishes an output sample. The adapter
maps typed statuses, hints and sample fields into the portable types without
changing units. See :ref:`motor-contract-feedback` and
:ref:`motor-contract-adapter`.

No additional PWM/GPIO/QEI assignment is introduced in this extension.
Encoder configuration remains in the Encoder driver documentation.

Concurrency and verification
----------------------------

The caller serializes complete Motor operations, including reads,
both Motor instances, shared PWM operations, Encoder dependency access
and root lifecycle. Public
operations are prohibited from ISRs. Users are quiesced before Deinit.
The actual locking mechanism and stress evidence remain deferred to
IT-MOTOR-008.

Verification should exercise the public status contract, ownership,
isolation, fault-latch recovery ordering and numerical reference. The
existing :ref:`motor-verification-plan` and
:ref:`motor-traceability-matrix` remain authoritative for objective
identifiers and evidence. The Makefile now exposes test-motor-encoder and test-motor-driver. Their
existence is not execution evidence. See :ref:`motor-interface-verification-plan`
for proposed generic and adapter verification. No new test result or
acceptance is asserted.
