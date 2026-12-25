.. _adr_013:

ADR-013: GPIO Resource Ownership and Abstraction
================================================



:Status: Proposed
:Priority: Medium
:Scope: Littlebot firmware

Context
-------

GPIO resources support multiple firmware functions, including motor
direction and enable signals, UART/PWM/QEI pin multiplexing and planned
visual indicators such as RGB LEDs. Peripheral drivers may need GPIO
configuration as part of their device-specific initialization. A
general-purpose GPIO module could reduce duplicated digital I/O logic
but could also create unnecessary abstraction and conflicting ownership.

Decision Drivers
----------------

* Unambiguous pin ownership and preservation of unrelated GPIO pins.
* Clear separation between device-specific and general-purpose I/O.
* Support for independent features such as status indicators.
* Avoidance of unnecessary abstraction and duplicated configuration.
* Predictable initialization and safe output states.

Considered Alternatives
-----------------------

* Configure GPIO independently inside every device: simple locally but
  can duplicate shared port management and lead to resource conflicts.
* Route every GPIO and pin-mux operation through a universal interface:
  centralizes access but may obscure peripheral-specific semantics.
* Use a selective GPIO abstraction with explicit resource ownership:
  keeps device-specific configuration local while supporting reusable
  general-purpose digital I/O.

Decision
--------

Propose a selective GPIO resource management strategy rather than
requiring every driver to use a universal GPIO interface.

Peripheral-specific pin multiplexing and device-specific sequences
remain in the relevant platform backend or designated board integration
code. A reusable platform-specific typed GPIO module should be introduced
when general-purpose digital inputs or outputs are shared across feature
modules, such as visual indicators. A hardware-independent GPIO
interface is justified only if consumers require backend substitution.

Allocation and Ownership
------------------------

Document pin and peripheral allocation in firmware design. Each GPIO
pin has one explicit configuration owner while active; shared use is
permitted only through a documented coordination contract.

The composition root or board integration code coordinates shared
peripheral clock ownership and initial configuration. A driver must not
reset or gate a GPIO port clock used by another module, overwrite
unrelated pin configuration, or reassign pins already owned by an
active peripheral.

Motor and Visual Interface Responsibilities
-------------------------------------------

Motor direction and enable semantics belong to the motor backend;
the GPIO mechanism does not decide motor direction or safe actuation.
An LED service may consume a reusable GPIO driver without depending on
motor hardware logic.

Initial level, polarity, pin mode and required safe state must be
documented for each device. The shared ownership rule does not itself
establish electrical safety. The actual GPIO module and its contract
may be developed once a second consumer or other design requirement
justifies it.

Consequences
------------

Positive Consequences
~~~~~~~~~~~~~~~~~~~~~

* Device-specific configuration remains near the relevant driver.
* General-purpose I/O can be reused without a mandatory universal HAL.
* Explicit ownership reduces accidental pin and port interference.
* LED and other features can evolve independently of motor control.

Negative Consequences
~~~~~~~~~~~~~~~~~~~~~

* A pin allocation registry or equivalent design record must be maintained.
* Coordinating shared ports and clocks requires integration discipline.
* A future GPIO abstraction may require refactoring some existing code.
* Hardware-safe output states need target-level verification.

Related Decisions
-----------------

* ADR-004: Hardware Abstraction and Driver Interfaces.
* ADR-005: Platform-Specific Hardware Backend Isolation.
* :ref:`adr_012`.
* :ref:`adr_015`.

This decision is proposed for review; it does not claim a separate
GPIO module has already been implemented.
