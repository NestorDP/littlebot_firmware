Serial Port Verification Plan
=============================

Purpose
-------

This document defines the verification strategy, procedures,
environment and acceptance criteria for the serial port module
of the Littlebot firmware.

The verification activities aim to demonstrate that the generic
serial port interface and its concrete backends satisfy the
requirements established in the serial port interface contract.

The verification process also establishes a reference methodology
for other firmware modules developed according to the standardized
C abstraction patterns.


Scope
-----

The verification process is divided into three categories:

* Generic serial port interface verification.
* Mock backend verification.
* Concrete backend integration verification.

Generic Interface
~~~~~~~~~~~~~~~~~

The generic interface verification covers:

* Public API behavior.
* Argument validation.
* Lifecycle management.
* State transitions.
* Backend operation dispatch.
* Raw byte-stream transfers.
* Partial and complete transfers.
* Error propagation.
* Validation precedence.
* Logical failure recovery.
* Instance independence.

Mock Backend
~~~~~~~~~~~~

The mock backend shall be independently verified to establish
confidence in the test infrastructure.

Its verification covers:

* Configurable operation statuses.
* Callback invocation records.
* Receive and transmit buffer management.
* Partial transfer simulation.
* Error injection.
* Invalid transfer count injection.
* Instance independence.

Concrete Backend
~~~~~~~~~~~~~~~~

The concrete backend verification covers the integration of the
generic serial port interface with the TM4C123 TivaWare UART driver.

The hardware integration activities include peripheral configuration,
data transmission, reception, error handling, resource ownership
and hardware failure recovery.

Concrete backend integration verification is deferred to a
dedicated hardware verification activity.


Reference Documents
-------------------

The following documents establish the applicable requirements
and development guidelines:

* Serial Port Interface Contract, version 0.2.
* C Abstraction Standard.
* Firmware Coding Standard.
* Firmware Coding Style.
* Serial Port Requirements Traceability Matrix.

The serial port interface contract is the normative reference
for the verification activities.

In case of inconsistency, the verification procedures shall be
reconciled with the approved contract.


Verification Strategy
---------------------

The verification strategy combines complementary verification
methods to establish confidence in the implementation.

Unit Testing
~~~~~~~~~~~~

Unit testing shall verify the functional behavior of the generic
serial port interface independently of the target hardware.

The production implementation shall be compiled into native host
test executables without modifications specific to individual
test cases.

A deterministic mock backend shall provide controlled stimuli
and observable backend behavior.

The unit test objectives are identified by UT-SP-001 through
UT-SP-032 in the serial port interface contract.

Mock Backend Verification
~~~~~~~~~~~~~~~~~~~~~~~~~

The mock backend shall be verified independently before being
used as a dependency of the generic interface unit tests.

Mock backend verification shall not depend on the production
generic interface implementation.

Structural Coverage Analysis
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Structural coverage analysis shall evaluate the extent to which
the generic serial port implementation is exercised by the
unit test suite.

The following coverage metrics shall be recorded:

* Function coverage.
* Line coverage.
* Branch coverage.

Coverage analysis shall be restricted to the production generic
serial port implementation.

Test infrastructure, mock implementations and third-party
libraries shall not contribute to the production coverage metrics.

Line coverage shall not be interpreted as equivalent to statement
coverage. Any limitations of the coverage measurement technique
shall be documented.

Runtime Analysis
~~~~~~~~~~~~~~~~

Host-based unit tests shall be executed with the following
runtime analysis tools when supported:

* AddressSanitizer (ASan).
* UndefinedBehaviorSanitizer (UBSan).

Runtime analysis complements functional verification by detecting
memory access violations and undefined behavior exercised during
test execution.

Static Analysis
~~~~~~~~~~~~~~~

Static analysis shall evaluate the implementation against the
configured firmware coding guidelines.

The verification activities include:

* Compiler diagnostic analysis.
* Clang-Tidy analysis.
* Code formatting verification.
* Review of documented coding standard deviations.

The configured tools provide partial support for coding standard
verification and do not independently establish MISRA C compliance.

Technical Review
~~~~~~~~~~~~~~~~

Technical reviews shall evaluate requirements that cannot be
fully established through automated unit testing.

The review objectives are identified by RV-SP-001 through
RV-SP-003 in the serial port interface contract.

The reviews shall address:

* Hardware and operating system independence.
* Memory allocation and ownership.
* Buffer lifetime.
* Synchronization responsibilities.
* Callback status restrictions.
* Error handling and recovery boundaries.

Integration Testing
~~~~~~~~~~~~~~~~~~~

Integration testing shall verify the behavior of concrete
serial port backends.

The integration verification objectives are identified by
IT-SP-001 through IT-SP-009 in the serial port interface contract.

Driver stubs may be used where appropriate. Requirements involving
physical peripheral behavior shall be verified on the target
hardware.


Verification Environment
------------------------

Host Verification Environment
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 35 65

   * - Component
     - Specification
   * - Operating system
     - Ubuntu 24.04 LTS
   * - Programming language
     - ISO C11
   * - Host compiler
     - GCC
   * - Build automation
     - GNU Make
   * - Unit testing framework
     - Unity
   * - Coverage instrumentation
     - GCC coverage instrumentation
   * - Coverage extraction
     - gcov
   * - Coverage reporting
     - gcovr
   * - Runtime analysis
     - AddressSanitizer and UndefinedBehaviorSanitizer
   * - Static analysis
     - Clang-Tidy
   * - Code formatting
     - Clang-Format
   * - Version control
     - Git

The exact tool versions and dependency revisions shall be
recorded as part of the verification evidence.

Target Verification Environment
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 35 65

   * - Component
     - Specification
   * - Microcontroller
     - TM4C123GH6PM
   * - Processor architecture
     - ARM Cortex-M4F
   * - Cross-compiler
     - arm-none-eabi-gcc
   * - Peripheral driver library
     - TivaWare
   * - Serial peripheral
     - UART
   * - Initial backend
     - TM4C123 TivaWare polling backend

The target verification environment shall be complemented by
the equipment required for each hardware verification procedure.

The initial polling backend shall be verified independently
of FreeRTOS. RTOS-specific integration shall be evaluated when
the backend is integrated into the application tasks.


Verification Procedures
-----------------------

Mock Backend Verification
~~~~~~~~~~~~~~~~~~~~~~~~~

The mock backend verification suite is located at:

.. code-block:: text

   tests/unit/test_mock_serial_backend.c

The suite shall establish the correctness of the mock behavior
before the mock is used for generic interface verification.

Generic Interface Verification
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The generic interface verification is organized according to
the public operations and lifecycle behavior.

.. list-table::
   :header-rows: 1
   :widths: 55 45

   * - Test suite
     - Responsibility
   * - ``test_serial_port_init.c``
     - Initialization
   * - ``test_serial_port_read.c``
     - Reception
   * - ``test_serial_port_write.c``
     - Transmission
   * - ``test_serial_port_deinit.c``
     - Deinitialization
   * - ``test_serial_port_lifecycle.c``
     - State transitions and operation sequences

Each test shall use an independent fixture and assert the
applicable observable properties:

* Returned status.
* Transfer count.
* Instance state.
* Backend binding.
* Callback invocation count.
* Buffer contents.
* Absence of unintended side effects.

The test suite shall include nominal, boundary, invalid-argument
and backend-failure scenarios.

Unit Test Execution
~~~~~~~~~~~~~~~~~~~

Execute the complete unit test suite using:

.. code-block:: bash

   make test-rebuild TEST_SANITIZE=1

The execution shall produce a test summary and return a nonzero
exit status if a verification procedure fails.

Structural Coverage Execution
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Generate the structural coverage reports using:

.. code-block:: bash

   make coverage

Evaluate the configured coverage thresholds using:

.. code-block:: bash

   make coverage-check

Inspect the detailed coverage report using:

.. code-block:: bash

   make coverage-view

Coverage analysis shall be performed independently of the
sanitizer-enabled verification build.

Static Analysis Execution
~~~~~~~~~~~~~~~~~~~~~~~~~

Execute the configured code quality checks using:

.. code-block:: bash

   make format-check
   make tidy-config
   make tidy

Application diagnostics shall be resolved or explicitly
documented and justified.

Requirements Adequacy Review
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Each verification procedure shall be reviewed against the
corresponding verification objective.

A successful test execution alone shall not establish that
all scenarios specified by the objective have been verified.

The review shall confirm that:

* All required stimuli are exercised.
* All applicable expected results are asserted.
* Invalid transitions and failure conditions are covered.
* Required operation and configuration combinations are covered.
* No required scenario is omitted without justification.

Identified verification gaps shall be resolved before closing
the corresponding verification objective.


Acceptance Criteria
-------------------

Generic Interface Acceptance
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 45 55

   * - Verification metric
     - Acceptance criterion
   * - Unit test execution
     - All applicable tests pass
   * - Unit verification objectives
     - All 32 objectives adequately verified
   * - Function coverage
     - 100 percent
   * - Line coverage
     - 100 percent of reachable lines
   * - Branch coverage
     - 100 percent of reachable branches
   * - State coverage
     - All three valid states exercised
   * - State-operation coverage
     - All applicable generic operation transitions exercised
   * - AddressSanitizer
     - No detected violations
   * - UndefinedBehaviorSanitizer
     - No detected violations
   * - Compiler diagnostics
     - No unexplained application diagnostics
   * - Static analysis
     - No unexplained application diagnostics
   * - Requirements traceability
     - All applicable requirements mapped to verification methods

The coverage thresholds are project-specific verification
targets. They shall not be interpreted as mandatory MISRA C
coverage requirements.

Any unreachable code, coverage exclusion or unmet acceptance
criterion shall be explicitly documented and justified.

Coverage reports shall contain the intended production source
and nonzero measurement denominators.

Mock Backend Acceptance
~~~~~~~~~~~~~~~~~~~~~~~

The mock backend shall satisfy the following criteria:

* All applicable mock verification tests pass.
* Transfer simulation is deterministic.
* Callback invocation records are correct.
* Error injection produces the configured behavior.
* Invalid count injection does not perform unsafe memory access.
* Independent mock instances do not interfere with each other.

Concrete Backend Acceptance
~~~~~~~~~~~~~~~~~~~~~~~~~~~

A concrete backend shall be considered verified only when:

* All applicable integration verification objectives pass.
* Hardware resource invariants are established.
* Failure recovery behavior is verified.
* Data transfer behavior satisfies the interface contract.
* Resource ownership and release behavior are verified.
* Outstanding operations are handled according to the contract.
* Identified deficiencies are resolved or formally dispositioned.

Successful generic interface verification shall not be interpreted
as successful concrete backend verification.


Requirements Traceability
-------------------------

Bidirectional traceability shall be established between:

* Normative requirements.
* Verification objectives.
* Verification procedures.
* Verification evidence.

The traceability relationships shall be maintained in
the requirements traceability matrix.

.. seealso::

   :doc:`traceability_matrix`

Verification execution status and verification adequacy status
shall be evaluated independently.

Execution Status
~~~~~~~~~~~~~~~~

The following execution statuses shall be used:

* Not executed.
* Passed.
* Failed.
* Blocked.

Adequacy Status
~~~~~~~~~~~~~~~

The following adequacy statuses shall be used:

* Pending review.
* Partial.
* Complete.
* Not applicable.

An objective shall be considered verified only when the applicable
verification procedures have passed, the adequacy review is
complete and the supporting evidence is available.


Verification Evidence
---------------------

Verification evidence shall provide sufficient information to
identify the implementation, environment, procedures and results
associated with a verification campaign.

The evidence shall include, where applicable:

* Verification execution timestamp.
* Git source revision.
* Working tree status.
* Dependency and submodule revisions.
* Compiler and verification tool versions.
* Unit test execution results.
* Runtime analysis results.
* Structural coverage reports.
* Coverage acceptance results.
* Static analysis results.
* Technical review records.
* Hardware integration verification results.

Local verification evidence may be stored in:

.. code-block:: text

   build/verification/serial_port/

Generated evidence shall be kept separate from the Sphinx
documentation build directory.

Evidence required for milestone verification shall be preserved
outside temporary build directories.

The verification report shall summarize the results and reference
the corresponding evidence.

.. seealso::

   :doc:`verification_report`


Deferred Verification Activities
--------------------------------

The following activities are deferred from the current generic
interface verification campaign:

* Concrete TM4C123 UART backend integration verification.
* Hardware failure injection and recovery verification.
* Peripheral ownership verification.
* FreeRTOS-specific integration verification.
* Automated verification environment capture.
* Automated verification evidence collection.
* GitHub Actions integration.
* Automated evidence publication and archival.

The deferred activities shall be tracked through dedicated
project issues.

Deferral shall not be interpreted as successful verification
or removal of the applicable requirements.


Verification Closure
--------------------

Generic Interface Closure
~~~~~~~~~~~~~~~~~~~~~~~~~

The generic interface verification campaign may be closed when:

* The interface contract has been reviewed and approved.
* The generic implementation satisfies the applicable requirements.
* All applicable unit tests pass.
* Structural coverage results satisfy the acceptance criteria.
* Requirements adequacy reviews are complete.
* Verification evidence has been preserved.
* Outstanding activities and limitations are documented.
* The verification report has been reviewed.

Concrete Backend Closure
~~~~~~~~~~~~~~~~~~~~~~~~

Concrete backend verification shall be closed independently
after completion of the applicable integration verification
procedures.

Full Module Closure
~~~~~~~~~~~~~~~~~~~

The serial port module shall be considered fully verified only
after the applicable generic interface, mock backend, technical
review and concrete backend verification activities have been
successfully completed.

Automated evidence collection is not a prerequisite for
verification closure, provided that equivalent evidence has
been collected and preserved manually.


Verification Deliverables
-------------------------

The verification process produces the following deliverables:

* Unit test source code.
* Mock backend implementation and verification tests.
* Requirements traceability matrix.
* Unit test execution records.
* Structural coverage reports.
* Technical review records.
* Hardware integration verification records.
* Serial port verification report.
