.. _adr_010:

ADR-010: Encoder Driver Architecture
====================================



:Status: Proposed
:Priority: High
:Scope: Littlebot firmware

Context
-------

The motor subsystem requires feedback about wheel or motor motion.
The TM4C123 provides quadrature encoder interface (QEI) peripherals
that can support encoder acquisition. Encoder acquisition is a
hardware-related responsibility distinct from motor actuation,
robot kinematics and closed-loop control.

Decision Drivers
----------------

* Independent acquisition of encoder feedback.
* Clear ownership of QEI resources, pins and configuration.
* Reusable feedback acquisition for motor backends.
* Deterministic state and explicit units and measurement semantics.
* Separate host and hardware verification.

Considered Alternatives
-----------------------

* Embed QEI management in each motor implementation: reduces initial
  module count but mixes acquisition with actuation and control.
* Implement a universal encoder interface immediately: supports multiple
  hardware implementations but adds an abstraction not yet justified.
* Separate typed encoder driver: isolates acquisition and enables reuse
  by the hardware backend while retaining direct calls.

Decision
--------

Adopt a separate stateful C encoder driver (ADR-002 Pattern A) for
platform-specific quadrature acquisition. Its instance owns or explicitly
borrows its configured encoder resources as specified by the design.
The motor backend composes the driver rather than directly managing
QEI registers.

The encoder driver provides acquisition capabilities defined by its
contract, including position, direction and velocity where required.
It does not implement wheel-speed controllers, vehicle kinematics or
application-specific odometry.

Hardware and Numerical Boundaries
---------------------------------

QEI configuration, pin multiplexing, counter limits, measurement window,
clock dependencies and encoder resolution belong to the component design.
The design must make position reference, sign convention, units, counter
wraparound, velocity derivation and the meaning of sampled values explicit.

Conversions depending on gearbox ratio, wheel diameter or robot geometry
belong to a clearly documented owner; do not assume raw encoder counts
are already wheel displacement or speed.

Integration and Verification
----------------------------

The composition root establishes resource allocation and lifecycle
dependencies. Each configured QEI resource has at most one active owner.
Shared clocks and GPIO resources must not be reset or disabled merely
because an encoder instance shuts down.

Host tests use controlled QEI and GPIO substitutes to exercise logic,
configuration, validation and boundary cases. Target tests establish
physical counting, direction, sampling behavior and timing. The
verification plan defines exact acceptance thresholds.

Consequences
------------

Positive Consequences
~~~~~~~~~~~~~~~~~~~~~

* Encoder acquisition can evolve independently of actuation.
* Hardware-specific QEI state is contained within a focused module.
* Acquisition logic can be unit-tested without the motor.
* The motor backend can compose feedback acquisition consistently.

Negative Consequences
~~~~~~~~~~~~~~~~~~~~~

* Explicit resource allocation and synchronization are required.
* Count interpretation and measurement units require consistent contracts.
* Host mocks cannot establish physical sensor behavior.
* Platform-specific acquisition is not automatically portable.

Related Decisions
-----------------

* ADR-002: Object-Oriented Design Emulation in C.
* ADR-005: Platform-Specific Hardware Backend Isolation.
* :ref:`adr_012`.
* :ref:`adr_013`.
* :ref:`adr_015`.

The encoder requirements, exact API and QEI configuration remain in
the corresponding requirements, design and verification documents.
