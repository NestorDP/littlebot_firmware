.. _adr_011:

ADR-011: Motor Driver Interface
===============================



:Status: Proposed
:Priority: High
:Scope: Littlebot firmware

Context
-------

The firmware control layer requires access to motor actuation and
feedback independently of the microcontroller peripherals used to
realize those capabilities. The concrete implementation may combine
PWM, GPIO and encoder acquisition. Exposing these implementation details
would couple motor-control logic to the current hardware.

Decision Drivers
----------------

* Hardware-independent motor actuation and feedback contract.
* Support for multiple motor instances.
* Clear separation of motor capabilities from controller algorithms.
* Testability using motor backend substitutes.
* Explicit units, error semantics and resource ownership.

Considered Alternatives
-----------------------

* Expose PWM, direction GPIO and QEI directly to controllers: couples
  the functional layer to concrete hardware.
* Put the controller algorithm in the hardware driver: mixes control
  policy and hardware access, limiting algorithm substitution.
* Define a motor driver interface: gives control code an abstraction
  matching the required capabilities, not underlying peripherals.

Decision
--------

Adopt a hardware-independent MotorDriver interface using ADR-002
Pattern B. An operations table and backend context bind each logical
motor to its concrete implementation. The motor interface defines
observable motor capabilities, not register accesses or peripheral
configuration.

The interface is independent of TivaWare and particular PWM or QEI
resources. Motor controllers may depend on this interface; the interface
does not depend on a PID implementation, robot kinematics, ROS 2
messages or a concrete motor backend.

Capability and Unit Semantics
-----------------------------

The component contract defines the actual supported operations, legal
command ranges, sign conventions, units, sampling semantics and error
behavior. In particular, a requested motor velocity, measured velocity
and normalized actuation command are different quantities. An operation
named SetVelocity does not itself establish a closed-loop velocity
guarantee; specify whether it sets a target or performs another
documented action.

Feedback must not be reported as measured when it is only a stored
command. Position reference and motor side or other identity information,
where exposed, are defined by the contract.

Lifecycle and Dependency Rules
------------------------------

Instance and backend lifetime, initialization, synchronization and
shutdown obligations are explicit. Binding to a motor interface does not
grant ownership of all shared peripheral resources.

The composition root provides the selected backend and the control layer
operates through the interface. A mock backend may implement the same
contract for controller verification. Exact operation names and signatures
are maintained in the component specification and source API.

Consequences
------------

Positive Consequences
~~~~~~~~~~~~~~~~~~~~~

* Control algorithms are decoupled from concrete motor hardware.
* Motor instances and test doubles can be composed consistently.
* Feedback and actuation semantics have a dedicated contract.
* Alternative backends can implement the same capabilities.

Negative Consequences
~~~~~~~~~~~~~~~~~~~~~

* Interface semantics require careful agreement between control and HAL.
* Function-pointer dispatch introduces some overhead.
* Generic capabilities may need extension when hardware changes.
* A backend must satisfy the documented contract; the interface alone
  does not guarantee physical motor performance.

Related Decisions
-----------------

* ADR-002: Object-Oriented Design Emulation in C.
* ADR-004: Hardware Abstraction and Driver Interfaces.
* :ref:`adr_010`.
* :ref:`adr_012`.
* :ref:`adr_014`.

The exact actuation and feedback API shall be reconciled with the current
motor interface contract before approving technical requirements.
