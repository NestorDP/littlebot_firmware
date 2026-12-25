.. _adr_014:

ADR-014: Firmware Error Handling and Status Reporting
=====================================================



:Status: Proposed
:Priority: Medium
:Scope: Littlebot firmware

Context
-------

Firmware components encounter invalid inputs, invalid lifecycle states,
temporarily unavailable resources and hardware errors. A consistent
strategy is needed for detecting and communicating failures without
exposing vendor-specific error codes or hiding partial operation
progress. Recovery responsibilities differ between generic interfaces,
hardware backends and functional components.

Decision Drivers
----------------

* Explicit and testable failure semantics.
* Predictable validation before operations and hardware side effects.
* Preservation of lifecycle and resource invariants where possible.
* Isolation of vendor-specific failure details.
* Appropriate handling of partial progress and uncertain hardware state.
* Avoidance of unnecessary logging or RTOS coupling in drivers.

Considered Alternatives
-----------------------

* Return boolean success/failure: compact but loses important distinctions
  such as invalid arguments, busy resources and hardware failures.
* Use one global error enumeration for all components: uniform but can
  force unrelated status meanings and weaken interface contracts.
* Use typed component statuses with common semantic conventions:
  preserves component-specific contracts while making failures consistent.

Decision
--------

Adopt explicit typed operation statuses and common error-handling
conventions. Each public component contract defines the allowed
statuses and their meaning. Use an explicit success status and distinguish
invalid arguments, invalid lifecycle states, temporary resource
unavailability and I/O failure where they are meaningful.

Do not introduce a universal enumeration or require every operation to
support all categories. Existing interface-specific status matrices
remain authoritative. Status codes are not substitutes for operation
postconditions and resource invariants.

Validation and Progress
-----------------------

Validate input arguments, lifecycle state and applicable binding or
ownership conditions before dispatch and side effects. Component
contracts define deterministic precedence, supported pointer and buffer
conditions and output behavior on failure.

Some operations are partially successful before returning an error.
Report reliable progress separately where the operation contract permits
it. A zero transfer count does not necessarily prove that no physical
action occurred. If progress is unknown, do not assume automatic retry
is safe.

Temporary absence of bytes or transmission capacity is normal for the
proposed nonblocking serial contract, not inherently an I/O error.

Recovery and Reporting Boundaries
---------------------------------

The backend translates hardware-specific errors and owns hardware
rollback and recovery. Generic interfaces preserve their logical
lifecycle guarantees according to the contract. If invariants cannot
be restored, do not falsely report a safe or healthy state; a defined
fault policy or a revised component lifecycle contract is required.

Functional and integration layers decide whether to retry, resynchronize,
report an error or inhibit motor actuation. Drivers should not perform
unrequested application-level retries or require a logging service.
Any diagnostic logging, counters or reporting mechanism must preserve
timing and concurrency requirements. Distinguish expected invalid
arguments from programming faults and physical hardware failures.

Consequences
------------

Positive Consequences
~~~~~~~~~~~~~~~~~~~~~

* Consistent failure semantics without a monolithic status namespace.
* Improved negative-path verification and failure traceability.
* Reduced leakage of platform-specific error codes.
* Explicit reporting of partial or uncertain operation progress.

Negative Consequences
~~~~~~~~~~~~~~~~~~~~~

* Status matrices and recovery contracts require careful maintenance.
* Error translation can lose hardware detail unless diagnostics are retained.
* Rollback and fault-path verification increase development effort.
* Component contracts may need revision when recovery guarantees are
  not feasible on target.

Related Decisions
-----------------

* ADR-004: Hardware Abstraction and Driver Interfaces.
* :ref:`adr_006`.
* :ref:`adr_007`.
* :ref:`adr_012`.
* :ref:`adr_015`.

This is a common policy, not a replacement for existing component status
enumerations or an assertion of current implementation conformity.
