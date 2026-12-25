.. _adr_005:

ADR-005: Platform-Specific Hardware Backend Isolation
=====================================================

:Status: Proposed
:Priority: High
:Scope: Littlebot firmware

Context
-------

The current firmware target is the TI TM4C123GH6PM microcontroller,
using TivaWare for hardware access and FreeRTOS for application
scheduling. Hardware configuration includes clocks, pin multiplexing,
UART, PWM, QEI and GPIO resources.

Hardware-independent interfaces provide a stable boundary, but their
benefits depend on locating platform-specific dependencies inside
concrete implementations and coordinating peripheral ownership during
system integration.

The serial and motor backend refactoring motivates an explicit rule for
where hardware-specific code is placed and how it interacts with other
drivers and the rest of the firmware.

Decision Drivers
----------------

* Containment of vendor and target dependencies.
* Explicit ownership of peripheral resources and shared clocks.
* Support for platform-specific initialization and error handling.
* Independent development and verification of functional code.
* Ability to replace or mock hardware implementations.
* Avoidance of duplicated peripheral management and monolithic adapters.

Considered Alternatives
-----------------------

Distribute platform-specific code across functional modules
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Allow functional components to configure and access microcontroller
peripherals directly. This minimizes initial abstraction effort but
creates vendor dependencies and risks inconsistent resource ownership.

Single platform adapter for all hardware
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Centralize all device operations in one platform-specific module.
This can simplify initial integration but increases coupling between
unrelated peripherals and makes component-level verification harder.

Component-oriented platform backends
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Use focused backends and concrete peripheral drivers, composed through
explicit dependencies. Shared resources are coordinated at the
appropriate ownership boundary rather than duplicated in each backend.

Decision
--------

Adopt component-oriented isolation of platform-specific hardware
implementations. Vendor-specific code belongs in concrete hardware
drivers, backends, or explicitly identified board/platform integration
code.

Backends implementing hardware-independent interfaces follow
:ref:`adr_004`. Concrete hardware drivers and backend composition
follow the C design patterns defined in :ref:`adr_002`.

Platform-specific implementation includes, where applicable:

* TivaWare and microcontroller register access.
* Peripheral, GPIO and pin multiplexing configuration.
* Hardware-specific clocks, interrupt and DMA configuration.
* Hardware-specific data conversion and error translation.
* Device-specific timing, initialization and shutdown procedures.

Such details must not leak into generic interface types or functional
components. Public headers for concrete backends may expose necessary
platform-specific configuration to integration code; this does not
permit such dependencies in generic interfaces.

Backend Composition
-------------------

Concrete backends may use lower-level peripheral drivers instead of
reimplementing their responsibilities.

::

   Motor interface
         ^
         | implements
   TM4C123 motor backend
      |             |
      v             v
   PWM driver    Encoder driver
      |             |
      +-----> Platform APIs

This example describes the intended architectural relationship. Actual
peripheral allocation, GPIO handling, encoder integration and API details
belong in the motor and peripheral design documents.

The UART backend similarly encapsulates UART-specific operations behind
the generic serial interface. Protocol processing remains outside the
UART hardware backend.

Resource Ownership and Initialization
-------------------------------------

Ownership must be defined for peripheral instances, generators, channels,
pins, clocks and shared state. Multiple logical consumers may use a
shared driver only through its documented resource and synchronization
contract.

For example, a PWM generator shared by both motor channels must have
one coordinated lifecycle owner. A motor backend that borrows a channel
must not independently reset or deinitialize the shared generator or
unrelated resources.

The composition root or designated board integration code coordinates
shared clock configuration, resource allocation, backend binding and
initialization order. Shutdown must respect dependencies and quiesce
users before releasing shared resources.

Hardware-specific failure handling, rollback, interrupt safety and
synchronization behavior are specified by the relevant driver contracts.
Isolation alone does not guarantee safety or correct hardware operation.

Build and Verification Boundaries
---------------------------------

Keep platform-specific source files and their dependencies distinguishable
in the build configuration. A host test may substitute a generic
interface or provide controlled mocks of vendor APIs for concrete driver
tests.

Avoid conditional platform logic scattered throughout functional code.
A future platform should provide its own backend implementations and
appropriate board integration without requiring unrelated consumers to
change, subject to compatibility with their requirements.

Concrete driver behavior, timing and actual electrical signals remain
subject to target verification.

Consequences
------------

Positive Consequences
~~~~~~~~~~~~~~~~~~~~~

* Reduced vendor and target coupling across firmware.
* Reusable low-level drivers and clearer backend responsibilities.
* Explicit shared-resource ownership and integration boundaries.
* More focused driver tests using controlled hardware substitutes.
* Improved ability to migrate supported functionality to another platform.

Negative Consequences
~~~~~~~~~~~~~~~~~~~~~

* Additional composition and initialization design effort.
* Shared peripherals require coordinated ownership and synchronization.
* Platform differences may require additional backend implementations.
* Hardware-specific code still requires target-dependent verification.
* Build configuration and mocks must evolve with platform dependencies.

Related Decisions
-----------------

* ADR-001: Firmware Layered Architecture.
* :ref:`adr_002`.
* :ref:`adr_004`.

Component-specific peripheral definitions, mathematical models, interface
contracts and verification plans belong in the respective engineering
documentation. This ADR defines the isolation and integration strategy,
not specific hardware configurations.
