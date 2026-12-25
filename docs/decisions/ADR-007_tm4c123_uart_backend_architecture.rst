.. _adr_007:

ADR-007: TM4C123 UART Backend Architecture
==========================================



:Status: Proposed
:Priority: High
:Scope: Littlebot firmware

Context
-------

The target firmware uses a TM4C123GH6PM microcontroller and the TivaWare
library. The generic serial transport must be realized by a hardware
backend without leaking details of UART, clocks, pins or registers into
the interface. The configured UART resource is a board integration
decision; the UART backend owns its specific hardware operations.

Decision Drivers
----------------

* Conformance with the generic serial transport contract.
* Isolation of target-specific dependencies.
* Explicit UART resource ownership and bounded peripheral access.
* Reinitialization, error translation and verification of actual I/O.
* Flexibility to evolve the transfer mechanism.

Considered Alternatives
-----------------------

* UART access inside the communication task: mixes scheduling, protocol
  processing and hardware control.
* Extend the generic interface with UART-specific types: makes the
  interface target-dependent.
* Concrete UART backend implementing SerialPort: confines UART operations
  to an independently testable implementation.

Decision
--------

Adopt a TM4C123/TivaWare UART backend implementing the SerialPort
operations table. The backend context owns its hardware-specific
configuration and implementation state. Backend-specific construction
binds the interface without activating hardware; activation and
deactivation follow the generic contract.

TivaWare calls, UART clock and pin configuration, hardware error
interpretation and peripheral readiness belong to the backend or
explicitly designated board integration code. No protocol framing,
nanopb processing or command dispatch is performed by the backend.

Transfer Strategy
-----------------

Use the simplest transfer mechanism that satisfies the serial contract.
A polling implementation using immediately available receive data and
transmit capacity is a reasonable baseline. Do not wait for future
capacity or data in a public transfer operation.

Interrupt-driven buffering or DMA may be introduced if performance
requirements justify them. Any replacement must preserve byte order,
bounded operation behavior, transfer counts and caller-buffer lifetime.
The selection of polling, interrupts or DMA is not fixed permanently by
this ADR.

Resource Ownership and Lifecycle
--------------------------------

Each active UART peripheral has at most one owner. Board-level shared
clock and pin ownership is coordinated during composition. Initialization
must avoid leaving partial ownership or outstanding operations on
failure, in accordance with the component contract.

Pending accepted transmissions must not be silently discarded on
shutdown. The v0.2 SerialPort contract proposes BUSY when transmission
is still pending; backend implementation alignment is required before
acceptance. Hardware failures are translated to the relevant interface
statuses; exact recovery and error reporting are defined in the design.

Consequences
------------

Positive Consequences
~~~~~~~~~~~~~~~~~~~~~

* UART-specific behavior is contained in the hardware layer.
* Backends can evolve without altering protocol processing.
* Explicit resource ownership simplifies initialization and shutdown.
* Host tests can substitute TivaWare while target tests exercise UART I/O.

Negative Consequences
~~~~~~~~~~~~~~~~~~~~~

* Backend configuration and resource coordination require additional code.
* Polling throughput and scheduling may need later optimization.
* Interrupt or DMA implementations add synchronization complexity.
* Hardware error reporting and recovery require target verification.

Related Decisions
-----------------

* ADR-005: Platform-Specific Hardware Backend Isolation.
* :ref:`adr_006`.
* :ref:`adr_008`.
* :ref:`adr_014`.

Exact UART selection, clock source, pins, baud rate and initialization
sequence belong to the UART backend design and requirements.
