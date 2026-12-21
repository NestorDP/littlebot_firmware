.. _encoder-requirements:

Encoder Driver Requirements
===========================

:Document ID: LBF-ENC-REQ-001
:Revision: 0.1
:Date: 2026-12-21
:Status: Candidate normative baseline; approval pending
:Contract: :ref:`encoder-driver-contract`

Scope and traceability
----------------------

The following proposed requirements define obligations for the Encoder
backend, its configuration and necessary root behavior. The word shall is
normative only after this baseline is approved. Backend software
requirements and system integration obligations are both allocated to
verification; a host mock cannot satisfy a physical requirement.

The current Workspace system requirements are general objectives without
stable IDs; consequently parent requirement IDs are TBD rather than
fabricated. Relevant themes are clear interfaces, reproducible builds,
independent testing and visible failures. The requirements supersede no
identified previously approved Encoder-specific IDs. The current
Motor/PWM contracts remain independently normative for their own scope.

Requirements
------------

Architecture
~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 26 74

   * - ID
     - Candidate requirement
   * - ENC-ARCH-001
     - The driver shall implement direct typed Pattern A operations using caller-owned zero-initialized storage and no dynamic allocation, FreeRTOS or TivaWare public-header dependencies.
   * - ENC-ARCH-002
     - The driver shall expose only acquisition and optional direction-hint functions; it shall not actuate PWM, Motor or implement control, odometry or communication.

Configuration
~~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 26 74

   * - ID
     - Candidate requirement
   * - ENC-CFG-001
     - The driver shall allocate RIGHT to QEI1/PC5/PC6 and LEFT to QEI0/PD6/PD7; C uses only the approved direction output (PF4 or PC7 respectively). Q shall not configure either optional output.
   * - ENC-CFG-002
     - The driver shall validate all enum domains, pointers and configuration limits before indexing hardware tables or modifying state; unsupported approved-domain profiles shall be rejected before claiming resources.
   * - ENC-CFG-003
     - Init shall copy the validated calibration and timing configuration; effective counts per wheel revolution shall be positive and specified per instance; no implicit 40-count default.
   * - ENC-CFG-004
     - The board allocation shall select the approved signal profile, input electrical characteristics, direction mapping, filter and count-rate/timing bounds; target use shall be blocked until HW-01 through HW-08 are resolved.

Ownership
~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 26 74

   * - ID
     - Candidate requirement
   * - ENC-OWN-001
     - Exactly one owner may claim each physical side; competing instances shall return BUSY without I/O; identity and stable storage shall be checked.
   * - ENC-OWN-002
     - An operation shall not alter the other side or Motor/PWM resources; shared GPIO clocks and unrelated pin, commit and mux fields shall be preserved.

Lifecycle
~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 26 74

   * - ID
     - Candidate requirement
   * - ENC-INIT-001
     - Init shall enable only needed peripherals, wait no more than 100000 readiness polls per peripheral, and never access unready peripheral registers.
   * - ENC-INIT-002
     - Init shall configure only the owned phase pins, handle PD7 commit protection, disable QEI/velocity/interrupt sources before programming, select approved mode, disable index reset, set maximum UINT32_MAX, clear position/pending status and enable acquisition in that order.
   * - ENC-INIT-003
     - In C, establish the approved initial hint by preloading only the owned direction latch before output enable and before QEI acquisition; Q shall not drive a direction GPIO.
   * - ENC-INIT-004
     - Successful Init shall leave I0, with no valid sample or established origin; intentionally no velocity timer or QEI interrupt acquisition shall be active in the proposed polling design.
   * - ENC-LIFE-001
     - The exact state/status precedence in the contract shall apply to Init, Sample, SetDirectionHint and Deinit, including rejected operations before Init or after Deinit; rejected arguments shall not mutate state or hardware.
   * - ENC-LIFE-002
     - After a detected post-claim Init failure or runtime IO/data-loss failure, the affected instance shall latch fault, retain ownership and reject normal operations until controlled Deinit.
   * - ENC-LIFE-003
     - Deinit shall quiesce only accessible, configured owned resources and set approved safe direction pin state; successful Deinit releases and clears instance; failure retains claim/fault. Partial Init cleanup shall respect progress flags.

Measurement
~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 26 74

   * - ID
     - Candidate requirement
   * - ENC-MEAS-001
     - The first successful acquisition of the counter and timestamp shall establish a zero relative sampling origin, return NOT_READY and leave the output untouched. Motion before origin is excluded.
   * - ENC-MEAS-002
     - Sample shall reject equal or too-early timestamps with NOT_READY and no acquisition/history change; regressed or excessive elapsed timestamps shall cause DATA_LOSS and fault.
   * - ENC-MEAS-003
     - Sample shall use one owned QEI raw position read per accepted acquisition attempt and compute signed delta in modulo 2^32 arithmetic, with explicit half-range ambiguity rejection and optional inversion.
   * - ENC-MEAS-004
     - Configuration shall ensure B(max_dt) < 2^31; Sample shall fault if abs(delta) exceeds B(dt) or int64 cumulative extension overflows, with no undefined signed arithmetic or narrowing conversions.
   * - ENC-MEAS-005
     - A successful Sample shall commit exact signed cumulative counts, signed delta, actual elapsed microseconds and timestamp together, with relative unwrapped position_rad and net average velocity_rad_s calculated per contract; zero delta yields zero velocity.
   * - ENC-MEAS-006
     - Numeric output shall be finite and match the double-reference tolerance max(1e-6, 2e-6*abs(reference)); position_counts remains authoritative across large angles.
   * - ENC-MEAS-007
     - Sample shall leave caller output unchanged on any non-OK result; only first-sample NOT_READY may establish origin; faults invalidate continuity and no historical sample shall be reported as current.

Direction
~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 26 74

   * - ID
     - Candidate requirement
   * - ENC-DIR-001
     - C samples shall report INFERRED and Q samples MEASURED; C sign remains conditional on physical motion matching the hint. The driver shall not claim absolute position, instantaneous speed or standstill.
   * - ENC-DIR-002
     - SetDirectionHint shall reject invalid hints, return UNSUPPORTED for Q, be idempotent for the current C hint, and use a masked single assigned output write with approved polarity after readiness checks when changed.
   * - ENC-DIR-003
     - The caller shall change C hints only with approved no-edge/reversal conditions and preserve last hint during coast; a closed-loop/odometry consumer requiring measured sign shall reject inferred data or use qualified independent sensing.

Diagnostics
~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 26 74

   * - ID
     - Candidate requirement
   * - ENC-DIAG-001
     - Detect observable inaccessible peripherals and raw quadrature errors in Q before/after position read; latch IO or DATA_LOSS respectively, retaining ownership. No fabrication of vendor void-call failures.
   * - ENC-DIAG-002
     - No successful zero delta or status shall be interpreted as disconnected-sensor detection, actual standstill, complete noise immunity or guaranteed no missed edges. Faults and sample age/quality shall be visible to the consumer.

Concurrency
~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 26 74

   * - ID
     - Candidate requirement
   * - ENC-CON-001
     - All public Encoder operations across both instances and shared GPIO configuration shall be serialized by the root; calls from ISRs are prohibited. The acquisition path shall not use timer interrupts, RTOS calls or unbounded waits.
   * - ENC-CON-002
     - The root shall supply an extended non-wrapping monotonic acquisition timestamp with bounded latency/error, validate physical maximum rate and service deadlines, and enforce feedback age at point of use.

Integration
~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 26 74

   * - ID
     - Candidate requirement
   * - ENC-INT-001
     - Before target experiments the root shall independently inhibit motor actuation and use approved electrical connections. Future Motor integration shall preserve exact status, signed counts, units, age and direction quality; no effort-to-speed substitution.

Verification
~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 26 74

   * - ID
     - Candidate requirement
   * - ENC-VER-001
     - The component shall be verified by static review, isolated host tests, component tests and target tests as allocated in the matrix. Proposed production coverage gates are at least 85% line and branch with uncovered risk paths reviewed; no acceptance without required evidence.

Baseline control
----------------

Use :ref:`encoder-baseline-review` to resolve ED-01 through ED-09
before approving the requirements. Use :ref:`encoder-traceability-matrix`
to review each change and retain stable IDs. A superseded requirement
must retain an explicit historical disposition. Unsupported profiles
require documented applicability, not deletion of test evidence.
