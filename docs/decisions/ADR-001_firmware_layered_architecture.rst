.. _adr_001:

ADR-001: Firmware Layered Architecture
======================================

Status
------

Accepted

Context
-------

The Littlebot firmware is responsible for managing hardware
resources, executing robot control algorithms, processing
sensor information, and providing communication with external
software components.

As the firmware evolves, the increasing number of hardware
peripherals and software components introduces additional
complexity and dependencies.

Without a clearly defined architectural organization, these
dependencies may compromise maintainability, portability,
testability, and the independent evolution of firmware
components.

An architectural structure is therefore required to establish
clear responsibilities, boundaries, and dependency rules
between firmware components.

Decision Drivers
----------------

* Separation of concerns.
* Maintainability and extensibility.
* Hardware independence of application logic.
* Independent development of firmware components.
* Support for unit and integration testing.
* Reduction of coupling between software components.
* Support for future hardware platform migration.
* Architectural consistency.

Considered Alternatives
-----------------------

Monolithic Architecture
~~~~~~~~~~~~~~~~~~~~~~~

Organize the firmware as a collection of functions and
modules without explicitly defined architectural layers.

This approach reduces initial development complexity but
may introduce strong coupling between application logic,
hardware configuration, and peripheral management.

Layered Architecture
~~~~~~~~~~~~~~~~~~~~

Organize the firmware into architectural layers with
explicit responsibilities and controlled dependencies.

This approach introduces additional architectural boundaries
but improves modularity, maintainability, portability,
and testability.

Decision
--------

The Littlebot firmware shall adopt a layered architecture.

Each architectural layer shall provide a well-defined set
of responsibilities and shall interact with other layers
through explicitly defined interfaces.

Hardware-specific implementation details shall be isolated
from application-level functionality.

The architectural layers are:

* Application Layer.
* Hardware Abstraction Layer.
* Platform Layer.

Application Layer
~~~~~~~~~~~~~~~~~

The Application Layer is responsible for implementing the
functional behavior of the robot.

Its responsibilities include:

* Robot operation and coordination.
* Control algorithms.
* Application-level data processing.
* Communication services.
* Application task management.

Application components shall access hardware functionality
through the abstractions provided by the lower layers.

Hardware Abstraction Layer
~~~~~~~~~~~~~~~~~~~~~~~~~~

The Hardware Abstraction Layer provides the boundary
between application-level functionality and hardware-specific
implementations.

Its responsibilities include:

* Providing hardware-independent access to device
  functionality.
* Isolating application components from platform-specific
  implementation details.
* Supporting the replacement of hardware implementations
  without unnecessary changes to application logic.

The architectural mechanisms used to implement hardware
abstraction shall be defined in separate Architecture
Decision Records.

Platform Layer
~~~~~~~~~~~~~~

The Platform Layer contains platform-specific resources
and dependencies required by the firmware.

Its responsibilities include:

* Providing access to microcontroller peripherals.
* Providing platform-specific support libraries.
* Managing low-level hardware resources.
* Supporting platform initialization.

Platform-specific dependencies shall not be exposed directly
to application components unless an explicitly documented
architectural exception exists.

Architectural Dependency Rules
------------------------------

The following dependency rules shall be observed:

* Higher-level components shall depend on explicitly
  defined interfaces rather than hardware-specific
  implementation details.

* Lower-level components shall not depend directly on
  application-level components.

* Platform-specific dependencies shall remain isolated
  within the appropriate architectural boundaries.

* Circular dependencies between architectural layers
  shall be avoided.

* Dependencies between components within the same layer
  shall be explicit and consistent with their
  responsibilities.

* Exceptions to these rules shall be justified and
  documented.

Consequences
------------

Positive Consequences
~~~~~~~~~~~~~~~~~~~~~

* Improved separation of responsibilities.
* Reduced coupling between application and hardware.
* Improved firmware maintainability.
* Improved support for independent component verification.
* Increased potential for hardware platform migration.
* Improved consistency during firmware evolution.

Negative Consequences
~~~~~~~~~~~~~~~~~~~~~

* Additional architectural design effort.
* Increased number of interfaces and components.
* Potential runtime and memory overhead introduced by
  abstraction mechanisms.
* Requirement for continuous architectural verification.
* Additional documentation and maintenance effort.

Scope
-----

This ADR establishes the fundamental layered organization
of the Littlebot firmware.

It does not define:

* Individual hardware driver contracts.
* Hardware abstraction implementation mechanisms.
* Object-oriented design mechanisms in C.
* Peripheral configuration.
* Communication protocols.
* Task scheduling strategies.
* Control algorithm implementations.
* Module-specific verification strategies.

These decisions shall be addressed by dedicated
Architecture Decision Records.

Related Decisions
-----------------

* ADR-002: Object-Oriented Design Emulation in C.
* ADR-003: Hardware Abstraction and Driver Interfaces.
* ADR-004: Platform-Specific Hardware Backend Isolation.
