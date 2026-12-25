.. _adr_015:

ADR-015: Firmware Verification and Hardware Mocking Strategy
============================================================



:Status: Proposed
:Priority: High
:Scope: Littlebot firmware

Context
-------

Littlebot firmware interacts with physical peripherals that cannot be
fully exercised in a conventional host unit-test process. The modular
firmware architecture separates generic interfaces and functional
components from hardware-specific drivers. This enables complementary
verification activities using substitute interfaces, mocked TivaWare
dependencies and integration on the actual target.

Decision Drivers
----------------

* Requirements-based traceability and reproducible evidence.
* Fast deterministic verification on the development host.
* Independent tests of generic interfaces and platform-specific logic.
* Detection of boundary, lifecycle and error-handling defects.
* Explicit distinction between software simulation and physical behavior.
* Practical incremental integration with the firmware build workflow.

Considered Alternatives
-----------------------

* Rely only on target tests: exercises physical behavior but makes
  exhaustive error injection and frequent regression testing difficult.
* Rely only on host tests with mocks: fast but cannot verify real
  electrical behavior, peripheral timing or hardware integration.
* Combine reviews, host unit/component tests and target integration:
  provides complementary evidence at each abstraction boundary.

Decision
--------

Adopt a layered, requirements-based verification strategy. Verification
objectives shall map to stable requirement identifiers and define
acceptance criteria and relevant evidence. Host-based verification and
target verification are complementary; passing a mock test does not
establish physical correctness.

The production generic interface or concrete driver source is compiled
into the applicable host test target. Test doubles replace dependencies
at a documented boundary, rather than modifying production behavior to
make individual tests pass.

Verification Methods
--------------------

* Review (RV): inspect architectural dependencies, resource ownership,
  constraints, numerical models and static analysis findings.
* Unit test (UT): exercise individual components, including normal,
  boundary, invalid-argument and injected-failure paths.
* Component test (CT): exercise cooperating software components or
  backend composition with controlled dependencies where applicable.
* Target integration test (IT): verify actual peripherals, resource
  interactions, timing and physical signals on hardware.

Retain existing component verification identifiers. The strategy does
not require renaming an existing classification or marking an objective
complete without evidence.

Mocking Boundaries
------------------

Generic interfaces and functional consumers can be tested using
deterministic mock backends through their operations tables. Concrete
TM4C123 drivers may be tested against substitutes for relevant TivaWare
APIs, such as UART, GPIO, PWM, QEI and clock management.

Mocks must model the documented observable dependency behavior needed
for the test, record relevant calls and support controlled error
injection. Do not model unverified hardware behavior as a proven fact.
Tests of invalid transfer-count reporting must not intentionally perform
out-of-bounds memory access.

Evidence and Acceptance
-----------------------

Host test targets should return failure status when assertions fail and
produce repeatable results. Coverage, static analysis and supported
sanitizers supplement verification; they do not by themselves establish
correctness or MISRA compliance. Explicitly justify exclusions and
deferred findings.

Each verification record identifies source revision, test environment,
toolchain/configuration, result and applicable requirement. Target tests
use appropriate measurement equipment and a safe test configuration,
including isolated motor power where applicable. Acceptance criteria
and measured results are maintained in verification documents; analytical
reference values are explained in component design.

Consequences
------------

Positive Consequences
~~~~~~~~~~~~~~~~~~~~~

* Frequent host regression tests with deterministic error injection.
* Clear separation of interface, backend and hardware verification.
* Improved requirement traceability and reproducibility.
* Early detection of lifecycle and dependency errors.
* Physical behavior is evaluated separately on the target.

Negative Consequences
~~~~~~~~~~~~~~~~~~~~~

* Mocks and fixtures must be maintained as interfaces and vendor APIs evolve.
* Inaccurate mocks can conceal real hardware interactions.
* Target tests require equipment, safe procedures and additional time.
* Coverage and evidence management increase engineering effort.

Related Decisions
-----------------

* ADR-003: Engineering Documentation Structure and Traceability.
* ADR-004: Hardware Abstraction and Driver Interfaces.
* ADR-005: Platform-Specific Hardware Backend Isolation.
* :ref:`adr_006`.
* :ref:`adr_007`.
* :ref:`adr_010`.
* :ref:`adr_012`.
* :ref:`adr_014`.

This ADR establishes a proposed verification policy. Test plans, actual
test execution, coverage results and target evidence remain separate.
