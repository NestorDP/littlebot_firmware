.. _pwm_tm4c123_verification_plan:

PWM Driver Verification Plan
============================

.. list-table:: Document identification
   :widths: 30 70

   * - Component
     - ``pwm_tm4c123_tivaware``
   * - Project
     - Littlebot Firmware
   * - Version
     - 0.1
   * - Status
     - Proposed; pending review and execution
   * - Requirements baseline
     - PWM Driver Contract, version 0.1 (proposed)
   * - Version
     - 0.2
   * - Status
     - Proposed; reconciled with the requirements
       traceability matrix; pending approval and execution
   * - Requirements baseline
     - PWM Driver Contract, version 0.2

Purpose and scope
-----------------

This plan defines the objectives, methods, environments, acceptance criteria
and evidence required to verify the shared PWM driver. Verification shall
establish that a single instance manages PWM0 generator 1 and that its two
channels operate independently throughout the supported lifecycle.

The device under test is the production header and source of
``pwm_tm4c123_tivaware``. Motor direction, braking, effort mapping, encoder
acquisition and closed-loop control are excluded. System-level ownership,
serialization and fault recovery are integration obligations and shall be
reviewed now and verified when the corresponding system components exist.

The normative requirements are defined in :ref:`pwm_driver_contract`.
This plan does not modify those requirements. Proposed implementation
policies shall be reconciled with the contract before baseline approval.

Verification methods
--------------------

* RV: source, architecture and documentation review, target compilation and
  static analysis.
* UT: host-based Unity tests of the production driver with substituted
  TivaWare functions and memory-mapped registers.
* IT: target-based integration tests using the actual TM4C123GH6PM and
  installed TivaWare library.

The original objective identifiers in the contract are retained. Additional
objectives refine the initial mapping without renumbering it. Each objective
may be implemented by multiple test cases. Test cases shall have unique
identifiers linked to their parent objective in the traceability matrix.

Verification environments
-------------------------

Host environment
~~~~~~~~~~~~~~~~

Use the existing Littlebot Unity test infrastructure on Ubuntu, a native C11
compiler, strict compiler warnings, AddressSanitizer and UndefinedBehaviorSanitizer
where supported, and gcov/gcovr for coverage. Record exact versions and flags.
Coverage and sanitizer runs may use separate builds.

Compile the production PWM source against test-only TivaWare headers and
substitutes. Substitute HWREG with an address-validated, writable simulated
register bank. Unknown addresses and unexpected calls shall fail the test.
The substitutes shall model shared register read-modify-write behavior,
peripheral readiness, period readback and call order. They shall support
fault injection and preserve unrelated register fields. Validate the test
doubles against the installed library semantics. Do not claim that the
register model simulates electrical behavior or PWM synchronization timing.

Each fixture shall begin with zero-initialized instance storage and known
register state. Release any acquired ownership through the public lifecycle
API during teardown. A failed cleanup shall fail the test; do not silently
reset the private owner pointer. Fault-injection cases that cannot recover
shall run in isolated processes or executables.

Target environment
~~~~~~~~~~~~~~~~~~

Use the ARM embedded toolchain, actual TivaWare library, TM4C123GH6PM board,
standalone test firmware, debugger and a two-channel oscilloscope or suitable
logic analyzer. Use an additional timing marker where needed. Record board
revision, clock configuration, probe settings, sample rate, bandwidth,
thresholds and measurement uncertainty.

.. list-table:: Proposed nominal configuration
   :header-rows: 1

   * - Parameter
     - Value
   * - Module and generator
     - PWM0 / PWM_GEN_1
   * - Output pins
     - PB4 / PWM_OUT_2; PB5 / PWM_OUT_3
   * - Counting mode and divider
     - Up/down; divider 1
   * - Nominal clock
     - 80 MHz, to be confirmed on target
   * - Nominal period
     - 25000 ticks (312.5 us at 80 MHz)
   * - Nominal frequency
     - 3.2 kHz at 80 MHz
   * - Proposed accepted period range
     - Even integers from 4 through 131070 ticks
   * - Polarity and dead-band
     - Active high; dead-band disabled

The proposed period range follows the inspected TivaWare up/down conversion
and the driver's minimum interior-width policy. Confirm device limits and
record the approved range before executing acceptance tests.

Isolate motor power and prevent actuation throughout standalone testing.
Connect instrument ground to board ground using appropriate probes. Do not
initialize the legacy motor driver or other users of the owned resources.
Do not halt the processor during waveform measurements unless testing debug
behavior explicitly. Debug halts can alter PWM behavior.

Review and static verification objectives
-----------------------------------------

.. list-table:: Review objectives
   :header-rows: 1
   :widths: 18 52 30

   * - ID
     - Objective and acceptance criteria
     - Requirement references
   * - RV-PWM-001
     - Review typed instance API, allocation, dependencies, caller storage,
       resource ownership and absence of motor semantics. Public header
       compiles independently of TivaWare and FreeRTOS.
     - GEN-001..006; OWN-003..005
   * - RV-PWM-002
     - Review caller serialization, exclusive lifecycle, ISR restrictions,
       shared register access and board-level fault recovery obligations.
     - CON-001..005; ERR-002; OWN-003..005
   * - RV-PWM-003
     - Compile production code for the target and run configured static
       analysis. Resolve or document every PWM-specific diagnostic.
     - GEN-001..005; VAL-001..006
   * - RV-PWM-004
     - Review installed TivaWare and device register semantics, period
       limits, quantization, update modes, fault overrides and pin mux.
       Confirm or revise proposed hardware policies before approval.
     - CFG-001..003; DUTY-006..008; INIT-005; CH-005
   * - RV-PWM-005
     - Review argument validation, error precedence,
       lifecycle state transitions, exclusive ownership,
       bounded readiness waits, hardware failure detection,
       initialization rollback, deinitialization failure
       handling and preservation of unrelated resources.
 
       Confirm that unsuccessful operations preserve the
       required instance state, ownership and caller
       output storage.
 
       Confirm the system-level motor inhibit and fault recovery policy.
     - OWN-001..002; OWN-004;
       INIT-001; INIT-003..004;
       DUTY-001..002; VAL-001..006;
       ERR-001..002; DEINIT-001..004
 
Requirement references omit the common ``PWM-`` prefix throughout this plan.
Static analysis is not evidence of full MISRA compliance.

Host unit verification objectives
---------------------------------

.. list-table:: Unit verification objectives
   :header-rows: 1
   :widths: 18 52 30

   * - ID
     - Objective and acceptance criteria
     - Requirement references
   * - UT-PWM-001
     - Successful Init copies configuration, initializes shared resources
       once, disables both channels and stores zero duties. Duplicate Init
       and second owner return their specified errors without hardware changes.
     - INIT-001..002; OWN-001..002
   * - UT-PWM-002
     - Exercise null pointers, invalid channels, unsupported periods,
       NaN, infinities and out-of-range duty. Check validation precedence,
       exact status and unchanged state, hardware and output storage.
     - VAL-001..006; CFG-002; DUTY-001..002
   * - UT-PWM-003
     - Inject readiness timeout separately for each peripheral. Verify finite
       polling, IO status, no ownership commit and successful retry after
       safe recovery.
     - INIT-003..004; ERR-001
   * - UT-PWM-004
     - Verify independent command storage, readback, disabled updates and
       preservation of the other channel's state and register configuration.
     - DUTY-003..005; CH-001..004
   * - UT-PWM-005
     - Exercise lifecycle matrix, idempotence, deinitialization order,
       state reset, ownership release and reuse by either instance.
     - VAL-003; CH-003; DEINIT-001..004
   * - UT-PWM-006
     - Inject incorrect period readback. Verify IO, no ownership commit,
       disabled outputs and stopped generator in the simulated hardware.
       Verify retry after safe recovery.
     - INIT-003; ERR-001
   * - UT-PWM-007
     - Exercise supported period boundaries and quantization at both channels,
       including ties, near-endpoint commands and exact endpoints. Verify
       valid compare values and correct endpoint register actions.
     - CFG-002; DUTY-006..007
   * - UT-PWM-008
     - Seed unrelated PWM and GPIO register fields with nonzero patterns.
       Verify preservation across initialization, channel operations and
       deinitialization. Verify no runtime shared-period reconfiguration.
     - OWN-004; CFG-003; CH-002; DEINIT-003
   * - UT-PWM-009
     - Inject detectable deinitialization failure. Verify IO and retained
       ownership and initialized state; verify recovery under the defined
       fault policy before further operation.
     - ERR-002; DEINIT-001..004
   * - UT-PWM-010
     - Verify intended initialization and shutdown ordering, including output
       gating, generator configuration, dead-band disable and pin mux.
       Confirm only intended synchronization fields are modified.
     - INIT-005; CH-005; DEINIT-001; OWN-004

Unit test boundary conditions
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Test periods 0, 1, 2, 3, 4, 5, 25000, 131068, 131069, 131070,
131071, 131072 and UINT32_MAX against the approved range. Exercise both
valid channels, the count sentinel and representable invalid enum values.
Exercise all API operations in both lifecycle states and invalid argument
combinations that distinguish validation precedence.

Test duty values -0.0, 0.0, 0.25, 0.5, 0.75, 1.0, negative and above-unity
values, NaN and both infinities. Include adjacent representable floats near
quantization thresholds and endpoints. Use an independent mathematical
oracle based on the exact float input, not a copy of the production
conversion function. For even period P, the proposed spacing is 2/P;
verify nearest realizable duty with ties toward the larger duty. Commands
rounding to either endpoint shall use the endpoint mechanism. For example,
P = 4 and D = 0.25 is an exactly representable tie.

Assert return status, instance state, caller output storage, relevant
register values and call counts/order as applicable. No physical waveform
claim may be inferred from a passing host test.

Target integration verification objectives
------------------------------------------

.. list-table:: Integration objectives
   :header-rows: 1
   :widths: 18 52 30

   * - ID
     - Objective and acceptance criteria
     - Requirement references
   * - IT-PWM-001
     - Capture startup, disabled state and shutdown on both pins. No
       unintended active pulse during initialization; both outputs inactive
       when disabled and after successful shutdown. Verify reinitialization.
     - INIT-002; INIT-005; CH-005; DEINIT-001..004
   * - IT-PWM-002
     - Measure period, polarity and duty at endpoints, interior values and
       near endpoints for both channels. Verify shared period and quantization
       within measurement uncertainty.
     - CFG-001..003; DUTY-006..007
   * - IT-PWM-003
     - Change, enable and disable each channel while the other operates.
       Verify the unaffected channel's period, duty and pulse continuity.
     - DUTY-003; CH-001..002; CH-004..005
   * - IT-PWM-004
     - Characterize endpoint transitions, re-enable with stored duty and
       update latency. Verify the DUTY-008 deadline and disabled-output
       behavior; record transient widths and durations.
     - DUTY-006..008; CH-003..005
   * - IT-PWM-005
     - Exercise serialized calls from both motor tasks and controlled shutdown
       after integration. Verify no lost register updates and no calls after
       deinitialization. Deferred until motor task integration.
     - CON-001..005; CH-002
   * - IT-PWM-006
     - Verify approved board-level motor inhibit and fault recovery with
       power stage isolated. Confirm fault-source configuration and inactive
       output behavior. Deferred until the board fault policy is established.
     - ERR-002; OWN-004; CH-005
   * - IT-PWM-007
     - Characterize the execution cost and program memory
       impact of the PWM pulse-width calculation on the
       target processor.
   
       Record minimum, mean and maximum observed execution
       cycles, execution-time variability, compiler flags
       and program memory contribution.
   
       Compare the results against the approved execution
       time budget.
   
       If the arithmetic representation is modified,
       demonstrate numerical equivalence against the
       approved quantization model.
   
       Deferred until the execution-time budget and
       target measurement environment are established.
     - Supporting characterization for PWM-DUTY-007;
       SR-PWM-026

Standalone execution sequence
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Use a test application with explicit status checks and identifiable test
steps. Hold each steady-state condition long enough for capture. Do not
use debugger pauses to create the hold intervals. The following table
specifies nominal steady-state duties at the pins, not transient behavior.

.. list-table:: Shared initialization and independence sequence
   :header-rows: 1
   :widths: 10 60 15 15

   * - Step
     - Operation
     - PB4
     - PB5
   * - 1
     - Initialize shared instance
     - 0%
     - 0%
   * - 2
     - Set channel 2 to 25% while disabled
     - 0%
     - 0%
   * - 3
     - Enable channel 2
     - 25%
     - 0%
   * - 4
     - Set channel 3 to 75% and enable
     - 25%
     - 75%
   * - 5
     - Set channel 2 to 50%
     - 50%
     - 75%
   * - 6
     - Disable channel 2
     - 0%
     - 75%
   * - 7
     - Re-enable channel 2
     - 50%
     - 75%
   * - 8
     - Set channel 3 to 0%
     - 50%
     - 0%
   * - 9
     - Set channel 3 to 100%
     - 50%
     - 100%
   * - 10
     - Deinitialize shared instance
     - 0%
     - 0%

Repeat with channel roles exchanged. Include repeated enable/disable calls,
changes while disabled, reinitialization and the minimum and maximum
approved periods. At each supported period exercise representative interior
commands and commands rounding to endpoints. Use instruments with sufficient
resolution for the selected pulse width; otherwise mark the measurement
inconclusive rather than passing it.

Timing and measurement criteria
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

For confirmed PWM clock frequency f and period P, the expected period is
P/f. The expected high duration is the quantized duty multiplied by P/f.
At P = 25000 and f = 80 MHz, nominal high durations for 25%, 50% and 75%
are 78.125, 156.25 and 234.375 us respectively.

Before testing, document clock tolerance, instrument uncertainty, logic
thresholds and the shortest detectable pulse. Compare measurements to the
quantized reference and use a documented uncertainty decision rule. For
quantization, the contractual error bound is half the realizable duty
spacing. If measurement uncertainty prevents a conclusive decision, use
higher-resolution instrumentation or complementary register evidence;
record remaining uncertainty explicitly.

Capture both channels simultaneously during updates. Exercise transitions
between zero, interior and unity commands in both directions, including
rapid disable/re-enable and successive duty updates at different counter
phases. Use a timing marker around API calls and capture sufficient cycles
before and after each transition. Record worst observed latency, unexpected
pulses, missing pulses and pulse widths. The DUTY-008 deadline is the end
of the first complete PWM period following successful return. A superseded
command need not be measured as a separate steady state; test isolated
commands for the deadline and characterize rapid sequences separately.

Local register synchronization does not establish atomic multi-register
updates. Immediate output gating can expose stale generator actions.
These are explicit verification risks. The draft contract does not require
all transitions to be glitch-free, but initialization and disabled-output
requirements remain mandatory. Define any additional motor-specific transient
limits before motor integration. Do not accept a timing failure by silently
changing the contract.

Coverage and traceability
-------------------------

The proposed host coverage targets are 100% line and branch coverage of the
production PWM source. Exclude Unity, test doubles and fixtures from the
production coverage denominator. Review uncovered branches individually;
any infeasible branch or justified exclusion requires documented approval.
Coverage does not establish correctness or replace requirements traceability.

The traceability matrix shall map every normative contract requirement to
one or more objectives and identify the responsible verification level.
Each executed case shall link to its objective, source revision, expected
result, actual result and evidence. System obligations shall remain visible
as deferred until verified. Requirement ranges in this plan are preliminary
mappings, not a completed traceability matrix.

Execution and evidence management
---------------------------------

Execute in order: baseline review, target compilation and static analysis,
test-double validation, host unit tests, coverage, standalone target tests,
traceability review and verification report. Execute deferred system tests
when their integration prerequisites are available.

Record source commit and dirty-tree status, contract and plan versions,
compiler and TivaWare versions, build flags, test commands, test firmware
revision, board and clock configuration, instrument settings, logs, coverage
reports, waveform captures, measured values and uncertainty. Retain raw
artifacts in the designated evidence archive; link them from the report.

Use the following result classifications:

* PASS: all applicable acceptance criteria satisfied with evidence.
* FAIL: at least one applicable criterion violated.
* BLOCKED: a prerequisite, measurement capability or required evidence is missing.
* NOT RUN: execution has not occurred.
* DEFERRED: an explicitly identified later integration activity.

Record defects and deviations with affected requirements, impact, corrective
action and retest evidence. Re-run affected tests after changes to the driver,
contract, test doubles, toolchain or hardware configuration.

Acceptance gates
----------------

Standalone driver acceptance requires an approved contract and plan,
successful target build, resolved or approved static analysis findings,
passing applicable unit and standalone integration tests, reviewed coverage,
complete requirement traceability and a reviewed verification report.

In particular, exclusive ownership, shared initialization, independent
channel operation, disabled pin levels, endpoints, timing and shutdown shall
be demonstrated before using the driver to actuate motors. Open fault-policy
or transient risks shall be resolved or explicitly bounded before powered
motor integration. Motor and encoder refactoring may proceed as development
work after standalone acceptance, but system acceptance requires completion
of IT-PWM-005 and IT-PWM-006 and all other applicable integration obligations.

No mandatory requirement may be marked satisfied solely because a test was
planned, a mock passed, or a coverage target was reached. A deferred test
is not a pass. Any contract change or deviation requires explicit review.

References
----------

* PWM Driver Contract, version 0.2.
* PWM Driver Requirements Traceability Matrix.
* Littlebot C abstraction and coding standards.
* Littlebot SerialPort verification documentation.
* Texas Instruments TM4C123GH6PM data sheet, PWM chapter.
* Installed TivaWare Peripheral Driver Library documentation and source.
* Unity, compiler sanitizer and gcov/gcovr documentation.

Record exact applicable reference revisions during baseline review. This
plan contains proposed verification activities only; no test execution,
physical measurements or compliance certification is claimed.
