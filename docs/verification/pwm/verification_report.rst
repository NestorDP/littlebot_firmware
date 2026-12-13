.. _pwm_tm4c123_verification_report:

PWM Driver Verification Report
==============================

.. list-table:: Document identification
   :widths: 30 70

   * - Project
     - Littlebot Firmware
   * - Component
     - ``pwm_tm4c123_tivaware``
   * - Version
     - 0.1
   * - Date
     - 2026-12-13
   * - Status
     - Draft; verification in progress
   * - Reviewed source baseline
     - ``493baea9a5b54df3091b72a758f82243cea7a474``

Introduction
------------

This report consolidates verification evidence for the shared TM4C123 PWM
hardware driver. Its scope includes architecture, ownership, lifecycle,
static analysis, numerical correctness, error handling, host unit tests
and target integration. The driver contract is the normative source of
requirements. Motor control, external fault handling and RTOS integration
are considered only where they affect driver obligations.

This is a living report, not a release acceptance certificate. Results
apply only to the reviewed revisions and stated conditions. Later changes
require impact analysis and applicable regression verification.

Verification environment
------------------------

.. list-table:: Environment and evidence
   :header-rows: 1
   :widths: 35 65

   * - Item
     - Configuration or evidence status
   * - Target
     - TM4C123GH6PM, Cortex-M4F
   * - Hardware allocation
     - PWM0/GEN1; PB4/M0PWM2 and PB5/M0PWM3
   * - Nominal system clock
     - 80 MHz; target confirmation pending
   * - PWM configuration
     - Up/down counting; divider 1; nominal period 25000 ticks
   * - Compiler
     - Arm GNU GCC 14.3.1 (previously reported)
   * - Static analysis
     - clang-tidy 18.1.3 (previously reported)
   * - TivaWare version and silicon revision
     - Record before target acceptance
   * - Build configuration
     - C11, Cortex-M4F, hard float, release optimization, STRICT=1
   * - Host test framework
     - Unity; PWM test execution pending
   * - Latest branch inspected for documentation paths
     - ``bc1743831f6122d89f95ea653f04d1c9e4a1a8b8``; not a verified source baseline

The earlier reviewed C and header blobs were respectively
``9e60118dbecbe3a4c1951bd885daa65c33b36827`` and
``4a0ea45eb45cb63aff7ce87e3c1b212dd9814d86``.
The exact revision associated with the earlier build logs must be recorded
before those logs are used as final regression evidence.

Status conventions
------------------

PASS denotes evidence supporting the stated verification scope. PARTIAL
means that only part of the obligation is supported. OPEN denotes an
unresolved issue. DEFERRED denotes an obligation assigned to a later
stage. NOT RUN denotes an activity without execution evidence. An accepted
finding disposition does not imply that deferred verification has passed.

Static verification results
---------------------------

RV-PWM-001 -- Architecture and interface review
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: reviewed; integration obligations and regression evidence pending.

The driver follows Pattern A (stateful C module), with explicit typed
instance pointers, caller-owned storage, no dynamic allocation, no RTOS
dependency and no motor-specific behavior. Public declarations do not
require TivaWare headers. The redundant mutable action array was removed.
The corrected header documents composition-root ownership, serialization
and prohibition of ISR calls.

GEN-001 through GEN-006 are supported at module level, subject to caller
preconditions. OWN-003 and OWN-005 remain integration obligations;
OWN-004 is partial because the PWM clock divider is global. Stable storage
address, exclusive allocation and external resource ownership must be
verified at the composition root. Naming convention alignment and complete
public preconditions remain subject to documentation review.

RV-PWM-002 -- Ownership, lifecycle and concurrency review
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: module review complete with deferred integration obligations;
hardware synchronization findings remain open under RV-PWM-004.

The driver maintains a single owner and commits initialization only after
successful configuration. Under serialized calls, a second instance is
rejected without disturbing the owner. Successful deinitialization clears
state and releases ownership. Failed shutdown retains ownership.

The driver is not thread-safe. All calls, including reads and operations
on different channels, require caller serialization. The recommended RTOS
integration uses one shared mutex outside the HAL; separate channel locks
cannot protect shared register read-modify-write operations. Initialization
and shutdown require exclusive access. The composition root must quiesce
users before deinitialization and inhibit actuation after lifecycle failure.

.. list-table:: Requirement review
   :header-rows: 1

   * - Requirement
     - Status
     - Evidence or remaining obligation
   * - CON-001, CON-002, CON-004, CON-005
     - DEFERRED
     - Integration serialization, lifecycle and ISR call-site audit
   * - CON-003
     - PASS
     - No internal RTOS synchronization dependency
   * - ERR-002
     - DEFERRED
     - External inhibit and fault recovery
   * - OWN-003, OWN-005
     - DEFERRED
     - Composition-root and resource allocation audit
   * - OWN-004
     - PARTIAL
     - Global clock coordination pending

RV-PWM-003 -- Compilation and static analysis
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: previous configured checks passed; final-baseline regression pending.

Previously supplied strict compilation output showed successful compilation,
linking and binary generation, with no project compiler warnings or errors
reported. The reported image used 21428 bytes of Flash and 23608 bytes of
SRAM. These are whole-image figures and do not establish PWM-specific memory
cost; unused driver sections may have been removed by the linker.

The source formatting check passed. Header formatting initially failed and
passed after formatting. The reported clang-tidy run generated 37 warnings
in non-user code, all suppressed by its configured filtering, with no
reported user-code errors. These results do not establish full MISRA C
compliance. Repeat all checks against the final source revision.

.. code-block:: bash

   make clean
   make STRICT=1
   make compile-db
   make tidy-file FILE=src/littlebot_hal/hardware_driver/pwm_tm4c123_tivaware.c TIDY_FLAGS="--warnings-as-errors=*"
   make format-check-file FILE=src/littlebot_hal/hardware_driver/pwm_tm4c123_tivaware.c
   make format-check-file FILE=include/littlebot_hal/hardware_driver/pwm_tm4c123_tivaware.h

RV-PWM-004 -- Hardware and numerical review
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: analytical review performed; synchronization corrective actions
and target verification remain open.

Hardware mapping and configuration
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Source inspection supports the allocation of PWM0/GEN1, comparator A for
channel 2 and comparator B for channel 3, separate output masks, shared
counter and disabled dead-band. Output polarity and electrical inactive
states require target confirmation. Fault output level configuration does
not establish fault-source routing or output suppression.

Period and quantization model
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

For up/down counting, with load value L and period P in clock ticks:

.. math::

   P = 2L, \qquad 4 \leq P \leq 131070, \qquad P \bmod 2 = 0

.. math::

   f_{PWM} = \frac{f_{SYSCLK}}{N_{DIV}P}

For the accepted floating-point duty command D:

.. math::

   Q = \left\lfloor LD + \frac{1}{2}\right\rfloor,
   \qquad W = 2Q, \qquad D_q = \frac{Q}{L}

For interior widths only, the comparator is C = L - Q. The duty spacing
is 2/P and the maximum absolute quantization error is 1/P. Zero and full
widths require separate output handling. The bounds describe steady-state
numerical behavior, not electrical or transient error.

At 80 MHz, divider 1 and P = 25000, the analytical frequency is 3200 Hz,
the period is 312.5 us, the load is 12500 and the clock tick is 12.5 ns.
There are 12501 realizable levels, spaced by 0.008 percentage points,
with maximum error 0.004 percentage points.

.. list-table:: Analytical reference values (P = 25000)
   :header-rows: 1

   * - Duty
     - Width (ticks)
     - Comparator
   * - 0
     - 0
     - N/A
   * - 0.25
     - 6250
     - 9375
   * - 0.5
     - 12500
     - 6250
   * - 0.75
     - 18750
     - 3125
   * - 1
     - 25000
     - N/A

The model was reviewed analytically. The installed TivaWare revision and
physical waveform results remain to be confirmed. The user indicated that
the numerical contract documentation activity was completed; the latest
contract contents have not been independently rechecked for this report.

Synchronization and channel independence
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Separate compare and action writes may cross a counter-zero synchronization
boundary. Immediate output enable may expose stale generator state during
rapid transitions. Software serialization alone does not resolve either
issue. Investigate global synchronization and controlled re-enable without
resetting the shared time base or disturbing the other channel. No global
synchronization design has yet been accepted or verified.

.. list-table:: Requirement-level analytical results
   :header-rows: 1

   * - Requirement
     - Status
     - Basis
   * - CFG-001..003
     - PASS
     - Shared period, supported range, immutable configuration
   * - DUTY-003
     - PARTIAL
     - Separate state; physical independence pending
   * - DUTY-006
     - PARTIAL
     - Endpoint selection reviewed; physical behavior pending
   * - DUTY-007
     - PASS
     - Analytical quantization model
   * - DUTY-008
     - OPEN
     - Update timing and coalescing semantics unresolved
   * - CH-001..003
     - PASS
     - Structural independence and idempotence
   * - CH-004..005
     - PARTIAL
     - Stored command semantics reviewed; physical transitions pending
   * - INIT-005
     - DEFERRED
     - Startup pulse measurement required

These seven PASS, four PARTIAL, one OPEN and one DEFERRED results are
review-level outcomes, not final hardware acceptance.

RV-PWM-005 -- Error handling and resource review
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: NOT RUN as a dedicated review.

Review validation precedence, bounded readiness waits, initialization
rollback, ownership retention on failed shutdown, resource side effects,
retry behavior and consistency of public status codes. Earlier observations
are not a substitute for completing this review.

Unit test results
-----------------

Status: NOT RUN for PWM. The previous SerialPort test results are not PWM
evidence. Compile the production PWM source against TivaWare substitutes
and simulated register access. Record test identifiers, revision, commands,
expected results, actual results and failures.

.. list-table:: Planned test groups (identifiers to reconcile with plan)
   :header-rows: 1

   * - Group
     - Status
   * - Initialization, ownership and copied configuration
     - NOT RUN
   * - Invalid arguments, period bounds, NaN and infinity
     - NOT RUN
   * - Readiness timeout, rollback and retry
     - NOT RUN
   * - Duty quantization, endpoints and rounding boundaries
     - NOT RUN
   * - Independent channels, stored commands and idempotence
     - NOT RUN
   * - Shutdown, failed shutdown and ownership reuse
     - NOT RUN

Period boundary cases include 0, 1, 2, 3, 4, 5, 6, 25000, 65534,
65536, 131068, 131069, 131070, 131071, 131072 and UINT32_MAX. Only even
values from 4 through 131070 are accepted. Test representable float values
on both sides of quantization boundaries, including minimum and maximum
periods. Verify no state or hardware changes on rejected arguments.

Coverage analysis
-----------------

Status: NOT RUN. Record line and branch coverage of production PWM code,
with justified exclusions. The proposed target is 100 percent line and
branch coverage or documented, reviewed exceptions. Coverage does not
replace requirement-based testing or physical waveform verification.

Hardware integration results
----------------------------

Status: NOT RUN. Begin with motor power isolated and observe PB4 and PB5
simultaneously using a suitable oscilloscope or logic analyzer. Record clock
configuration, silicon and TivaWare versions, instrument uncertainty,
waveform captures and actual results.

.. list-table:: Planned target activities
   :header-rows: 1

   * - Activity (initial contract identifiers)
     - Objective
     - Status
   * - IT-PWM-001
     - Startup, inactive state and shutdown
     - NOT RUN
   * - IT-PWM-002
     - Frequency, duty and endpoints
     - NOT RUN
   * - IT-PWM-003
     - Independent channel operation
     - NOT RUN
   * - IT-PWM-004
     - Duty and enable transitions
     - NOT RUN
   * - IT-PWM-005
     - Serialized tasks and controlled shutdown
     - NOT RUN

Reconcile these identifiers with the approved verification plan before
execution. Exercise 0 to 25, 25 to 75, 75 to 25, 25 to 100, 100 to 25,
100 to 0 and 0 to 100 percent transitions, rapid disable/re-enable and
multiple commands per period. Measure unexpected pulse widths, missing
pulses, transition duration and disturbance of the other channel.

Findings and corrective actions
-------------------------------

The following register consolidates previous review findings. Historical
identifiers are preserved. Where findings overlap, cross-reference rather
than count them as independent defects. Source corrections identified in
earlier reviews still require final-baseline regression evidence.

.. list-table:: Historical findings register
   :header-rows: 1
   :widths: 17 48 35

   * - ID
     - Finding
     - Disposition
   * - SR-PWM-001
     - Immediate enable can expose stale output
     - OPEN; see SR-PWM-027
   * - SR-PWM-002
     - Nonatomic compare/action updates
     - OPEN; see SR-PWM-024
   * - SR-PWM-003
     - Electrical inactive state at startup/shutdown
     - DEFERRED target measurement
   * - SR-PWM-004
     - Board fault policy
     - DEFERRED; see SR-PWM-025
   * - SR-PWM-005
     - Readiness failure recovery
     - DEFERRED; see SR-PWM-023
   * - SR-PWM-006
     - Global PWM clock ownership
     - DEFERRED integration audit
   * - SR-PWM-007
     - Double arithmetic overhead
     - Accepted disposition; see SR-PWM-026
   * - SR-PWM-008
     - Iteration-based readiness timeout
     - OPEN characterization under RV-PWM-005
   * - SR-PWM-009..018
     - Earlier compilation, formatting, helper declaration, header, branching and mask-type findings
     - Earlier corrective work reported; reconcile individual records and repeat regression
   * - SR-PWM-019
     - Redundant mutable action array
     - Removal confirmed at reviewed baseline
   * - SR-PWM-020
     - Type naming convention inconsistency
     - Proposed standard alignment; confirm documentation
   * - SR-PWM-021
     - Incomplete public preconditions
     - Header improvements confirmed; integration audit pending
   * - SR-PWM-022
     - Incorrect supported period range
     - Corrected analytically; target confirmation pending

SR-PWM-023 -- Failed shutdown and fault recovery
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Failed deinitialization can retain initialized state and ownership while
hardware availability is uncertain. Normal channel calls may still be
accepted. Retain the two-state driver model provisionally and require the
composition root to inhibit actuation and prevent further calls until
recovery. Verify this policy before powered motor integration. No external
fault recovery implementation is claimed.

SR-PWM-024 -- Nonatomic hardware register updates
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: OPEN. Compare and action updates can cross a synchronization
boundary. Investigate global synchronization using the exact device and
TivaWare semantics, including generator-wide effects and pending commands.
Do not use time-base synchronization as a per-channel update mechanism.
Demonstrate coherent updates and independence on target before closure.

SR-PWM-025 -- Board-level fault policy
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: DEFERRED, high priority before powered integration. A configured
fault output level does not establish fault sources or suppression.
Define the board fault and motor inhibit policy, allocate ownership and
verify the resulting electrical behavior.

.. _sr_pwm_026:

SR-PWM-026 -- Double-precision arithmetic performance
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. list-table:: Finding disposition
   :widths: 30 70

   * - Verification activity
     - RV-PWM-004
   * - Affected function
     - ``CalculatePulseWidth()``
   * - Related requirement
     - PWM-DUTY-007
   * - Classification
     - Performance optimization opportunity
   * - Priority
     - Low
   * - Disposition
     - Accepted as implemented
   * - Performance verification
     - Deferred

The Cortex-M4F accelerates single-precision but not double-precision
floating-point arithmetic. Software-assisted double arithmetic may increase
execution time and program memory consumption. No numerical violation was
identified in the analytical review. Double intermediates preserve the
rounding policy near quantization boundaries; simply replacing them with
float may change the selected pulse width.

Retain the current implementation. Optimize only after measured cost
establishes a need, and demonstrate numerical equivalence with the driver
contract before accepting any replacement. The user indicated completion
of the implementation-rationale documentation; the latest source comment
has not been independently checked. Performance characterization remains
pending as defined in :ref:`dvo_pwm_arithmetic_performance`.

SR-PWM-027 -- Stale waveform exposure during re-enable
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: OPEN. Immediate output gating can expose previously active action
state before synchronized updates take effect. Investigate together with
SR-PWM-024. Verify endpoint-to-interior transitions and rapid disable and
re-enable without disturbing the other channel.

SR-PWM-028 -- Update latency and command coalescing
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: OPEN. Multiple accepted commands may be superseded before hardware
activation. Proposed contract clarification (not yet approved): unless
superseded, a duty update establishes the requested quantized steady-state
output by the end of the next complete PWM period following successful
return. Commands before synchronization may coalesce, with the most recent
accepted command taking precedence. Characterize transient behavior on
target and verify the timing bound before acceptance.

SR-PWM-029 -- Inactive GPIO configuration sequence
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Status: OPEN, low priority. Initialization writes low before and after
GPIO output configuration; deinitialization lacks the second write in the
reviewed baseline. Consider a shared private helper to standardize the
sequence. This is not proof of glitch-free electrical behavior.

Deferred verification obligations
---------------------------------

Deferred obligations remain tracked until evidence is reviewed. They do not
constitute passed requirements. The identifiers below preserve the earlier
proposed integration obligations; reconcile them with the approved plan.

.. list-table:: Integration obligations
   :header-rows: 1
   :widths: 20 55 25

   * - ID
     - Obligation
     - Status
   * - DVO-PWM-001
     - Stable instance storage address and lifetime (GEN-006)
     - Pending
   * - DVO-PWM-002
     - Composition-root lifecycle ownership (OWN-003)
     - Pending
   * - DVO-PWM-003
     - Exclusive channel allocation (OWN-003)
     - Pending
   * - DVO-PWM-004
     - Global clock coordination (OWN-004)
     - Pending
   * - DVO-PWM-005
     - External hardware resource audit (OWN-005)
     - Pending
   * - DVO-PWM-006
     - Serialization, ISR exclusion and lifecycle integration (CON-001..005)
     - Pending
   * - DVO-PWM-007
     - Motor inhibit and fault recovery (ERR-002)
     - Pending

.. _dvo_pwm_arithmetic_performance:

PWM arithmetic performance characterization
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. list-table::
   :widths: 30 70

   * - Origin
     - :ref:`sr_pwm_026`
   * - Component
     - ``pwm_tm4c123_tivaware``
   * - Verification method
     - Target performance measurement
   * - Execution stage
     - Target integration testing
   * - Status
     - Pending

Objective
^^^^^^^^^

Characterize the execution cost and program memory consumption associated
with PWM duty-cycle calculation and update operations.

Verification procedure
^^^^^^^^^^^^^^^^^^^^^^

* Inspect the generated object code for software-assisted double-precision
  arithmetic operations.
* Measure execution cycles using the Cortex-M4 DWT cycle counter, after
  confirming availability and enabling it.
* Characterize minimum, mean and maximum observed execution time.
* Evaluate execution-time variability and instrumentation overhead.
* Evaluate associated program memory consumption, accounting for linker
  garbage collection and shared arithmetic routines.
* Compare measured execution cost against the motor control subsystem
  timing budget.

The maximum observed execution time is not a formally established WCET.
Record interrupt conditions and measure representative update paths.

.. code-block:: bash

   arm-none-eabi-nm build/release/project/src/littlebot_hal/hardware_driver/pwm_tm4c123_tivaware.o | grep __aeabi_
   arm-none-eabi-objdump -d -S build/release/project/src/littlebot_hal/hardware_driver/pwm_tm4c123_tivaware.o

Acceptance criteria
^^^^^^^^^^^^^^^^^^^

The measured execution cost shall be compatible with the allocated motor
control subsystem timing budget. The timing budget shall be established
before final performance acceptance. If optimization is required, the
alternative implementation shall preserve the numerical behavior specified
by PWM-DUTY-007.

Required evidence
^^^^^^^^^^^^^^^^^

* Source revision and toolchain configuration.
* Compiler optimization settings.
* Processor clock configuration.
* Execution-time measurement results.
* Program memory consumption analysis.
* Comparison against the allocated timing budget.
* Numerical equivalence results, if optimization is performed.

Verification summary
--------------------

.. list-table:: Activity status
   :header-rows: 1

   * - Activity
     - Current disposition
   * - RV-PWM-001
     - Reviewed; deferred integration and regression evidence
   * - RV-PWM-002
     - Reviewed; deferred integration and open synchronization findings
   * - RV-PWM-003
     - Previous checks passed; final regression pending
   * - RV-PWM-004
     - Analytical review complete; corrective actions open
   * - RV-PWM-005
     - NOT RUN
   * - PWM unit tests and coverage
     - NOT RUN
   * - Target integration and performance
     - NOT RUN

Final acceptance requires resolution of applicable open findings,
completion of requirement-level traceability, regression checks, unit
and coverage evidence, and target verification. Deferred system obligations
must be resolved before the relevant integration acceptance gate.

Conclusion
----------

The reviewed driver is structurally consistent with the selected stateful
C abstraction and its numerical model is supported analytically. The
current double-precision calculation is retained. Hardware synchronization,
transition behavior, fault handling and final verification evidence remain
incomplete. The driver is not yet accepted for powered motor integration.

References
----------

* PWM driver contract, ``docs/architecture/pwm_driver_contract.rst``.
* Littlebot C abstraction standard, ``docs/architecture/c_abstraction_standard.rst``.
* `Reviewed firmware commit <https://github.com/NestorDP/littlebot_firmware/commit/493baea9a5b54df3091b72a758f82243cea7a474>`_.
* `TM4C123GH6PM data sheet <https://www.ti.com/lit/ds/symlink/tm4c123gh6pm.pdf>`_, PWM chapter.
* TivaWare Peripheral Driver Library User's Guide and installed driverlib
  sources (exact version to be recorded).
* Previous static review discussions and user-supplied compilation and
  analysis output; archive original evidence before final acceptance.
