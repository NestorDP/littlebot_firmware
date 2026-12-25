.. _adr_004:

ADR-004: Hardware Abstraction and Driver Interfaces
===================================================

:Status: Proposed
:Priority: High
:Scope: Littlebot firmware

Context
-------

Littlebot firmware includes motor control, communication and device
management on the TM4C123 platform. Direct dependencies on vendor
peripheral APIs in functional components would couple robot behavior
to a particular microcontroller and complicate independent verification.

The historical architecture audit (LBF-ARCH-AUD-001, issue #3)
identified motor and serial wrappers that performed peripheral
configuration during software instance construction, serial operations
that relied on global hardware functions, and driver headers that
exposed hardware dependencies. It also identified unclear ownership of
encoder state shared between tasks and interrupt handlers, and
communication tasks coupled to both protocol and hardware configuration.

The refactoring of the motor and serial subsystems motivates stable
hardware-independent contracts and explicit ownership of concrete
resources. These historical observations explain the decision; they do
not describe verified defects in the current branch.

Decision Drivers
----------------

* Isolation of functional logic from vendor and microcontroller APIs.
* Stable behavioral contracts with explicit units and error semantics.
* Support for interchangeable implementations, mocks and host tests.
* Explicit ownership of peripheral configuration and mutable state.
* Controlled dependency direction consistent with firmware layers.
* Predictable resource and latency costs.
* Avoidance of unnecessary abstraction of private hardware details.

Considered Alternatives
-----------------------

Direct access to vendor hardware APIs
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Functional components call TivaWare directly. This is initially
straightforward but mixes control or protocol logic with hardware
configuration and ties consumers to a platform.

Universal peripheral abstraction
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Define a hardware-independent interface for every peripheral. This
can support portability but introduces additional APIs, bindings and
maintenance even for private implementation details.

Selective hardware-independent driver interfaces
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Expose interfaces where functional consumers require
hardware-independent capabilities. Keep concrete peripheral drivers
behind those boundaries unless a separate abstraction is justified.

Decision
--------

Adopt selective hardware abstraction through explicitly defined driver
interfaces. High-level consumers shall depend on hardware-independent
capability contracts; platform-specific backends implement those
contracts using the required low-level hardware services.

This ADR is the authoritative standard for hardware abstraction
boundaries. C-level abstraction patterns, naming, validation,
lifecycle and memory rules are defined in :ref:`adr_002`.
Platform-specific isolation is further addressed in :ref:`adr_005`.

Architectural Boundaries
------------------------

::

   Functionality / RTOS integration
                  |
                  | uses
                  v
   HAL hardware-independent interface
                  ^
                  | implements
   HAL concrete hardware backend
                  |
                  | uses
                  v
   Concrete peripheral drivers / vendor services

The diagram represents dependency direction, not a mandatory extra
runtime wrapper for every hardware operation. The interface mechanism
follows ADR-002 Pattern B where substitution is required. Concrete
low-level drivers may use Pattern A or a conventional C API when
independent implementations are not required.

.. list-table::
   :header-rows: 1
   :widths: 28 42 30

   * - Boundary
     - Responsibility
     - Excluded responsibility
   * - Hardware-independent interface
     - Define the capabilities required by consumers.
     - Register access, board pin assignments and vendor-specific
       configuration.
   * - Platform-specific backend
     - Adapt the generic contract to hardware behavior; compose
       required drivers and resources.
     - Application protocol or control-policy decisions.
   * - Concrete peripheral driver
     - Manage peripheral operations, configuration and state within
       its documented ownership boundary.
     - High-level application semantics.
   * - Functionality layer
     - Implement control, protocol and other firmware behavior using
       abstract capabilities.
     - Direct vendor peripheral access.
   * - RTOS integration
     - Establish task execution, synchronization and coordination.
     - Bypassing component contracts to manipulate private hardware
       state.

The composition root is the integration code that establishes storage,
hardware configuration, bindings and initialization order. It may
know concrete types without exposing them through independent contracts.

Hardware-Independent Interface Standard
---------------------------------------

Public interface declarations shall be independent of TivaWare headers,
register definitions, platform-specific peripheral identifiers and
configuration structures. A generic contract shall not include or
depend on a concrete backend. Vendor dependencies may appear in
concrete backend or driver headers where necessary; keep them within
implementation files wherever practical.

Define capabilities in terms meaningful to consumers, not a replica
of hardware registers or vendor function signatures.

Each interface shall define, as applicable:

* Supported operations and observable behavior.
* Hardware-neutral types, semantic enumerations, units and ranges.
* Preconditions, postconditions, result and status semantics.
* Initialization and deinitialization obligations.
* Buffer capacities, lengths, const qualification and ownership.
* Timing, blocking behavior and partial-operation guarantees.
* Failure behavior, including output validity and recoverability.
* Concurrency, reentrancy and allowed task or interrupt contexts.
* Resource and state ownership that affects consumer behavior.

Do not expose private backend state or require consumers to interpret
hardware register values. Backend implementations shall map
platform-specific results into documented interface semantics.
Do not silently reinterpret invalid values (for example, an unknown
motor side) as a valid alternative.

The public contract shall be independent of FreeRTOS-specific types
unless the boundary is explicitly designated as RTOS integration.
Scheduling, synchronization and interrupt mechanisms shall be
implemented at the appropriate boundary without unnecessarily
exposing platform details.

Backend Composition and Resource Ownership
------------------------------------------

A backend may aggregate or borrow typed drivers, configurations and
other resources. Prefer composition over duplicate implementations
of the same peripheral functions.

Separate software instance initialization from ownership of hardware
initialization. A backend or driver may configure hardware as part of
its lifecycle only when it is the designated owner or coordinates with
the owner through an explicit contract.

For each hardware resource, the component design shall document:

* Which component owns configuration, startup, shutdown and recovery.
* Which components borrow or share the resource.
* Exclusive versus shared access and the allowed instance count.
* Initialization dependencies, order and failure handling.
* How repeated or conflicting configuration is prevented.
* How interrupt handlers and task-level operations access shared data.

A wrapper shall not independently configure a peripheral already owned
and initialized by another module unless reconfiguration is explicitly
authorized by the resource contract. Multiple software instances do
not establish independent physical peripherals.

For shared peripherals, distinguish configuration of the peripheral
module from configuration of its channels. Resource ownership may be
centralized in a dedicated driver or established by explicit
integration; it need not impose a generic polymorphic interface.

Mutable driver and interrupt state shall have a single documented
owner. Do not define independent copies of shared state in public
headers. Apply the concurrency and lifetime rules of :ref:`adr_002`
to all task/ISR data exchange; assess atomicity and synchronization on
the actual target.

Dependency Direction and Integration
------------------------------------

Functional consumers shall not depend on platform-specific backends.
Backends depend on their implemented contracts and required hardware
services. Low-level drivers shall not depend on higher-level robot
behavior or task policy.

The composition root shall:

* Provide and retain valid instance storage and dependencies.
* Select concrete backend configurations and compatible operations
  tables.
* Bind interfaces to backends using the rules of :ref:`adr_002`.
* Coordinate resource initialization and activation before consumers
  or tasks use the services.
* Propagate initialization failures and coordinate shutdown in a
  safe dependency order where shutdown is supported.

Runtime backend selection is not required. A compile-time selection
or binding during startup is sufficient whenever it meets the
consumer requirement. Binding must not bypass declared resource
ownership or lifecycle constraints.

Application to Firmware Components
----------------------------------

The following mapping illustrates the intended architecture. Component
contracts, pin assignments, timing parameters and algorithm choices
remain authoritative in component design, not in this ADR.

Serial communication
~~~~~~~~~~~~~~~~~~~~

The serial interface exposes raw byte-stream transport. It shall
distinguish input from output buffers and define capacities, transfer
counts, status semantics and blocking behavior where applicable.
Message framing, message identification, serialization (including
nanopb) and application protocol processing are separate concerns.

A concrete UART backend owns or explicitly obtains the UART resources
it uses. UART identity, baud-rate configuration, pin mapping and
interrupt or DMA implementation are backend-specific. Separate
interface instances may represent different transports or UARTs,
subject to actual resource ownership and contract limits. Context
dispatch shall identify the bound instance rather than implicitly
selecting a global UART.

Motor control
~~~~~~~~~~~~~

The motor driver interface represents motor capabilities in
hardware-neutral terms. Consumer-visible quantities, side identifiers,
direction semantics, units and valid ranges shall be defined by the
motor contract. Physical direction mapping shall be demonstrated on
hardware; do not infer it solely from integer constants.

The platform-specific motor backend may compose PWM, GPIO and encoder
services. PWM channel selection, pin polarity, encoder resources and
register operations belong to the concrete implementation. Shared
PWM module configuration shall not be independently repeated by each
motor instance without an explicit ownership rule.

The control algorithm and RTOS task use the motor contract rather than
directly configuring the peripherals. The exact motor operations are
defined by the component contract and generated API.

Low-level peripheral drivers
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

PWM, encoder and GPIO services may remain direct, typed modules within
the HAL hardware implementation. Introduce a separate hardware-neutral
interface only when consumers, alternative implementations or testing
requirements justify a meaningful independent boundary.

A direct driver can still be tested with vendor-API test doubles.
Where a higher-level interface exists, its backend may also be
substituted with a contract-compatible host implementation.

The encoder driver shall document its interrupt/task state ownership
and data access guarantees. Hardware resource allocation, MCU
configuration, mathematical conversion models and peripheral
verification belong in the relevant component's design documentation.

Documentation and Verification
------------------------------

The documentation organization defined by ADR-003 applies:

* General firmware layer relationships are documented in
  ``design/`` as part of the firmware architecture.
* Each HAL interface and concrete driver or backend is documented
  within its corresponding component folder under the HAL layer.
* Component requirements, interface guarantees, internal design,
  hardware configuration, mathematical models and verification are
  recorded in separate subject-specific files when applicable.
* Public declarations and implementation usage reference are
  generated through Doxygen and integrated into ``api/``.
* Architecture rationale and cross-component standards belong in
  ``decisions/``, not in duplicate abstraction-standard documents.

Verification shall address the boundary and its implementation
according to component requirements:

* Compile the independent interface and consumer code in an
  appropriate host environment without vendor or RTOS dependencies.
* Review include and link dependencies for architectural direction.
* Test observable contract behavior, including invalid arguments,
  failed initialization and status propagation.
* Use compatible mock or fake backends to test consumer logic and
  correct instance selection.
* Exercise backend resource ownership, shared-peripheral
  configuration and initialization-failure paths with suitable tests.
* Verify hardware mappings, electrical behavior, timing, concurrency
  and interrupts on the target when required.

Mock and host tests establish software behavior under modeled
conditions. They do not replace target-specific measurements or
hardware verification. Component verification documents shall identify
the applicable tests, acceptance criteria and recorded evidence.
The historical audit does not establish present-day conformity.

Consequences
------------

Positive Consequences
~~~~~~~~~~~~~~~~~~~~~

* Hardware-independent control and communication logic.
* Reduced coupling to TivaWare and the TM4C123 platform.
* Clearer ownership of peripherals and shared resources.
* Improved independent testing and backend substitution.
* Efficient concrete peripheral drivers where abstraction is
  unnecessary.
* Explicit separation of general abstraction rules from
  component-specific interface contracts.

Negative Consequences
~~~~~~~~~~~~~~~~~~~~~

* Interface contracts require careful design and maintenance.
* Backend adaptation and resource binding require integration effort.
* Hardware-specific capabilities may not fit a generic contract.
* Context dispatch and target timing must be assessed where relevant.
* Hardware independence does not remove synchronization obligations.
* Host verification cannot demonstrate electrical behavior or
  complete target timing correctness.

Related Decisions
-----------------

* ADR-001: Firmware Layered Architecture.
* :ref:`adr_002`.
* :ref:`adr_003`.
* :ref:`adr_005`.

This ADR consolidates the hardware abstraction rules previously
discussed in LBF-ARCH-STD-001 and informed by LBF-ARCH-AUD-001. It
does not replace individual component requirements, contracts,
hardware configuration or verification records.
