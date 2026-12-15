.. _motor-verification-plan:

Motor Driver Verification Plan
==============================

:Status: Proposed

Objective and scope
-------------------

Verify every requirement in :ref:`motor-driver-contract` through host unit tests
and standalone target integration tests. Wheel control accuracy and full robot
integration are excluded.

Prerequisites
-------------

* Review and baseline the contract against actual C headers and schematics.
* Independently validate relevant TivaWare mocks, including reset behavior,
  call recording, resource isolation and failure injection where supported.
* Execute the complete SerialPort and PWM regression; retain its evidence.
* Establish the motor power-stage truth table and safe operating limits.

Host verification
-----------------

Use the existing Unity/Makefile infrastructure with strict compiler warnings.
Use backend spies for interface dispatch and validated mocks for hardware calls.
Expected results must be derived independently from the contract, not copied
from implementation expressions. Reset mock state before each case. Where
TivaWare functions return void, inject errors only at real fallible interfaces;
otherwise use inspection or supported hardware diagnostics.

.. list-table::
   :header-rows: 1
   :widths: auto

   * - Case
     - Stimulus / procedure
     - Expected result
   * - MOT-UT-001
     - Valid configuration; initialize
     - Success; drive disabled; correct configuration applied
   * - MOT-UT-002
     - Null instance/configuration and missing required operations
     - Defined error; no unsafe hardware calls
   * - MOT-UT-003
     - Spy backend; invoke each supported operation; inject error
     - Correct context, arguments, call count and result
   * - MOT-UT-004
     - Two instances with distinct contexts; interleave commands
     - No cross-instance state or calls
   * - MOT-UT-005
     - Minimum, maximum, adjacent invalid values; nonfinite if applicable
     - Valid boundaries accepted; invalid values rejected without output changes
   * - MOT-UT-006
     - Positive commands at representative magnitudes
     - Forward polarity and expected PWM magnitude
   * - MOT-UT-007
     - Negative commands including minimum valid value
     - Reverse polarity and expected PWM magnitude; no signed overflow
   * - MOT-UT-008
     - Zero from idle, forward and reverse
     - Active drive disabled; configured stop policy applied
   * - MOT-UT-009
     - Forward to reverse and reverse to forward; ordered mock log
     - Disable precedes direction change; required delay precedes re-enable
   * - MOT-UT-010
     - Inject failure at each fallible backend operation
     - Error propagated; shutdown attempted; no further unsafe enable
   * - MOT-UT-011
     - Command before initialization, after deinit and in fault state
     - Command rejected; no active drive
   * - MOT-UT-012
     - Deinitialize while idle and driving
     - Disable before resource release; defined lifecycle state
   * - MOT-UT-013
     - Seed unrelated mock register bits/resources
     - Unrelated resources preserved
   * - MOT-UT-014
     - Sweep command range and quantization boundaries
     - Expected independent reference mapping; monotonic magnitude
   * - MOT-UT-015
     - Inject failure at each initialization stage
     - No drive enabled; acquired resources handled per ownership policy

Target integration verification
-------------------------------

Use a standalone TM4C123 test firmware, a current-limited supply, suitable
motor/bridge fixture and oscilloscope or logic analyzer. Start with the motor
unpowered or disconnected where practical, then use a mechanically secured
low-energy setup. Provide an accessible independent shutdown. Do not inject
short circuits or destructive faults. Record board revision, pin mapping,
clock, PWM settings, instrument settings and measured values.

.. list-table::
   :header-rows: 1
   :widths: auto

   * - Case
     - Stimulus / procedure
     - Expected result
   * - MOT-IT-001
     - Power up and initialize; exercise feasible startup failure
     - No unintended active-drive pulse; startup state matches contract
   * - MOT-IT-002
     - Forward and reverse at low drive with safe fixture
     - Measured direction signals and motor direction match configuration
   * - MOT-IT-003
     - Command zero from both directions
     - PWM and bridge state match approved stop mode
   * - MOT-IT-004
     - Capture reversal with oscilloscope
     - Disable/direction/enable sequence and measured dead time meet specification
   * - MOT-IT-005
     - Inject a safe, supported backend fault
     - Fault reported; shutdown attempted and physical output state recorded
   * - MOT-IT-006
     - Deinitialize from active drive
     - Output disabled before resources are released
   * - MOT-IT-007
     - Exercise motor while observing unrelated configured resources
     - No unintended resource changes
   * - MOT-IT-008
     - Measure PWM at endpoints and intermediate commands
     - Duty and frequency within approved tolerances

Execution and evidence
----------------------

Run the existing host regression using the following known Makefile targets
from the firmware repository root (confirm target availability first):

.. code-block:: bash

   make test-clean
   make test-build
   make test-run

Capture command output and exit status, Git revision, compiler version, test
counts and coverage reports. Use the project's actual coverage target once
confirmed. Preserve raw hardware captures and firmware build logs alongside
case results. Do not mark an unexecuted test as passed.

Acceptance criteria
-------------------

* All applicable contract requirements have reviewed verification mappings.
* All required cases pass, or approved deviations are explicitly documented.
* No unresolved safety-critical failure or unexpected drive activation.
* Dependency regression passes and relevant mocks have independent evidence.
* Statement and branch coverage are reported for the motor implementation;
  numerical targets require project approval. Uncovered safety paths require
  justification and additional verification where feasible.
* Hardware timing and PWM tolerances are approved before target acceptance.

Results shall be recorded in :ref:`motor-verification-report`.
