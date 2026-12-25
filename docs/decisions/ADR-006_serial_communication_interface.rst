.. _adr_006:

ADR-006: Serial Communication Interface
=======================================



:Status: Proposed
:Priority: High
:Scope: Littlebot firmware

Context
-------

Littlebot requires communication between its firmware and external
software. The transport mechanism must be usable by the communication
subsystem without requiring knowledge of a TM4C123 UART peripheral or
TivaWare. The Serial Port Interface Contract v0.2 proposes a raw byte
stream exposed through an operations table and backend context. It also
defines lifecycle, memory ownership and bounded transfer behavior.

Decision Drivers
----------------

* Hardware independence of communication functionality.
* Binary transparency, including zero bytes and delimiter values.
* Predictable transfer behavior and explicit transfer progress.
* Ability to test communication using substitute backends.
* Explicit lifecycle and caller-managed storage.

Considered Alternatives
-----------------------

* Direct UART API: simple, but couples protocol and functional code to
  TivaWare and specific peripheral resources.
* Message-oriented serial interface: convenient for a single protocol,
  but couples transport to framing and serialization.
* Raw byte-stream interface: exposes transport capabilities without
  interpreting the protocol; the caller manages partial transfers.

Decision
--------

Adopt a hardware-independent SerialPort interface represented by the
Pattern B operations table and backend context described in ADR-002.
The interface exposes initialization, read, write and deinitialization
operations. Binding is distinct from hardware activation.

Read and write transfer raw bytes without adding or removing delimiters.
The proposed v0.2 contract specifies nonblocking progress: operations do
not wait for future data or capacity. Partial and zero-byte successful
transfers are normal and actual progress must be communicated explicitly.
Accepted transmit bytes do not imply physical transmission completion.

Binding, Lifetime and Ownership
-------------------------------

The generic interface validates the binding and manages logical lifecycle
state. Backend creation binds an inactive instance, while initialization
acquires hardware resources. Rebinding is permitted only when inactive
and safe according to the contract. Caller-owned object and context
storage must remain valid throughout use; operation tables are immutable
and have static lifetime under the proposed contract.

The generic interface does not depend on TivaWare or FreeRTOS. Callers
serialize access unless an amended contract explicitly provides another
guarantee.

Error and Recovery Boundary
---------------------------

Return status and progress separately. Propagate conforming backend
errors and reject invalid transfer counts according to the contract.
Treat unknown progress as unknown rather than assuming a safe retry.
Hardware recovery belongs to the backend; protocol recovery belongs
to the protocol layer.

The existing v0.2 contract is the basis for the precise validation
order, required status codes, lifecycle transitions and buffer lifetime.
This ADR does not independently redefine those requirements.

Consequences
------------

Positive Consequences
~~~~~~~~~~~~~~~~~~~~~

* Communication code is independent of the UART implementation.
* Binary data can pass through without protocol-specific modifications.
* Mock transport can support host-side verification of consumers.
* Bounded transfers and explicit progress make scheduling more predictable.

Negative Consequences
~~~~~~~~~~~~~~~~~~~~~

* Consumers must handle incremental read and write progress.
* Binding and lifetime rules create additional integration responsibilities.
* Nonblocking semantics may require buffering or scheduling in upper layers.
* Existing backend behavior must be reconciled with the proposed contract.

Related Decisions
-----------------

* ADR-002: Object-Oriented Design Emulation in C.
* ADR-004: Hardware Abstraction and Driver Interfaces.
* :ref:`adr_007`.
* :ref:`adr_008`.

Reference specification: Serial Port Interface Contract v0.2. Its
proposed status and unverified implementation alignment are retained.
