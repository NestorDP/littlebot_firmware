.. _adr_002:

ADR-002: Object-Oriented Design Emulation in C
==============================================

:Status: Proposed
:Priority: High
:Scope: Littlebot firmware

Context
-------

Littlebot firmware is implemented in C on a resource-constrained
microcontroller. It must support independent instances, persistent
algorithm state, explicit resource ownership and interchangeable
implementations without requiring a C++ runtime or unnecessary
runtime overhead.

An initial static architecture audit of the former implementation on
the main branch (LBF-ARCH-AUD-001, issue #3) identified inconsistent
object-like abstractions. The motor wrapper duplicated function
pointers and coupled instance construction to peripheral
configuration; the PID controller did not retain all its required
state; the serial wrapper lacked instance-specific dispatch. Driver
and task code also exhibited implicit dependencies, inconsistent
validation and unclear ownership of shared resources.

These observations motivated a common C abstraction standard
(LBF-ARCH-STD-001, issue #4). The serial and motor refactoring further
motivates separating stateful concrete implementations from
hardware-independent interfaces. The audit was a historical source
inspection, not a build, runtime verification or MISRA assessment of
the refactored firmware.

Decision Drivers
----------------

* Compatibility with C and the embedded toolchain.
* Explicit state, dependencies, ownership and instance lifetime.
* Encapsulation, composition and controlled substitution.
* Predictable memory consumption and execution overhead.
* Support for static analysis, host-side testing and maintainability.
* Consistent naming, initialization and error semantics.
* Avoidance of unnecessary allocation, inheritance and indirection.

Considered Alternatives
-----------------------

Procedural modules with global state
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Use functions operating on module-level state. This is appropriate for
some fixed singleton resources or stateless operations, but unrestricted
mutable globals complicate independent instances, ownership and testing.

Uniform polymorphic interfaces
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Represent every component through an operations table and context.
This offers a uniform object model but adds storage, indirect calls
and validation even when substitution is unnecessary.

Selective object-oriented emulation in C
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Use typed stateful modules by default and operations tables only when
substitution has a clear architectural benefit. Retain ordinary C
functions for stateless or simple singleton modules where appropriate.

Decision
--------

Adopt selective object-oriented design emulation in C as the firmware
abstraction standard. This ADR is the authoritative source for the
general C abstraction rules; :ref:`adr_004` defines their application
at hardware abstraction boundaries.

The terms *shall*, *should* and *may* indicate a mandatory rule, a
recommended practice and a permitted option, respectively. Such rules
apply to new and refactored components; legacy deviations shall be
tracked and evaluated during scheduled refactoring. Adoption of the
standard is subject to maintainer approval.

The objective is to exploit C structures and functions to express
state, dependencies, composition and substitution, not to reproduce a
universal object model or all features of an object-oriented language.

Supported Abstraction Patterns
------------------------------

Pattern A: Stateful C module
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

A concrete component is represented by a typed instance and ordinary
C functions operating on that instance.

* Persistent state shall be associated with the instance; algorithm
  history shall not be unintentionally reset on every operation.
* Operations shall receive an appropriately qualified typed instance
  pointer, conventionally named ``self``.
* Configuration and algorithm parameters shall have explicit meaning.
* Initialization shall establish a predictable valid state.
* Direct calls shall be used unless substitution is justified.
* Instance storage is normally provided by the owner.
* Visible structure fields are not automatically part of the behavioral
  contract. Consumers shall respect the documented access boundary.

Illustrative declarations for a stateful controller:

.. code-block:: c

   typedef struct
   {
       float kp;
       float ki;
       float kd;
   } ExampleControllerParameters;

   typedef enum
   {
       EXAMPLE_CONTROLLER_STATUS_OK = 0,
       EXAMPLE_CONTROLLER_STATUS_INVALID_ARGUMENT,
       EXAMPLE_CONTROLLER_STATUS_NOT_INITIALIZED
   } ExampleControllerStatus;

   typedef struct
   {
       ExampleControllerParameters parameters;
       float integral;
       float previous_error;
       bool initialized;
   } ExampleController;

   ExampleControllerStatus ExampleController_Init(
       ExampleController *self,
       const ExampleControllerParameters *parameters);

   ExampleControllerStatus ExampleController_Update(
       ExampleController *self,
       float setpoint,
       float measurement,
       float *output);

The example assumes the appropriate standard headers and illustrates
structure and signatures only; it does not specify a PID algorithm or
the actual controller API.

Pattern B: Interface with operations table and context
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

A generic interface contains a reference to an operations table and
an explicit backend context. The interface establishes the contract;
each backend implements that contract and owns or references its
concrete state.

::

   Consumer
      |
      v
   Interface (ops, context)
      |
      v
   Concrete backend instance

* Define a dedicated operations type with exact, compatible function
  signatures and consistent status semantics.
* Use a shared, immutable ``static const`` operations table for
  each implementation whenever possible.
* Every instance-dependent operation shall receive the instance or
  backend context explicitly.
* The selected context shall correspond to the operations table.
  Prefer a typed context where that preserves decoupling; a
  ``void *`` context is permitted for heterogeneous backends and
  shall be converted to its correct type within the implementation.
* Avoid casts between incompatible function-pointer types and
  conversions that discard required const qualification.
* Validate the interface, required table entries and context before
  dispatch or establish those invariants at binding and preserve them
  throughout use.
* Binding shall not implicitly transfer ownership.
* Operation tables, contexts and other borrowed resources shall
  remain valid for the complete period in which they may be used.
* Do not add a second lifecycle state when a single authoritative
  source of initialization state is sufficient.

Illustrative declarations for a replaceable implementation:

.. code-block:: c

   typedef enum
   {
       EXAMPLE_INTERFACE_STATUS_OK = 0,
       EXAMPLE_INTERFACE_STATUS_INVALID_ARGUMENT,
       EXAMPLE_INTERFACE_STATUS_NOT_INITIALIZED,
       EXAMPLE_INTERFACE_STATUS_ERROR
   } ExampleInterfaceStatus;

   typedef struct
   {
       ExampleInterfaceStatus (*initialize)(void *context);
       ExampleInterfaceStatus (*read)(
           void *context, uint8_t *buffer, size_t capacity,
           size_t *bytes_read);
       ExampleInterfaceStatus (*deinitialize)(void *context);
   } ExampleInterfaceOps;

   typedef struct
   {
       const ExampleInterfaceOps *ops;
       void *context;
   } ExampleInterface;

   ExampleInterfaceStatus ExampleInterface_Read(
       ExampleInterface *self, uint8_t *buffer,
       size_t capacity, size_t *bytes_read);

The public function enforces the interface contract and delegates to
the bound implementation. The example assumes the appropriate
standard headers and is not a source-level declaration of any actual
Littlebot interface.

Pattern Selection
-----------------

.. list-table::
   :header-rows: 1
   :widths: 25 40 35

   * - Approach
     - Use when
     - Representative application
   * - Conventional C functions
     - No instance state or substitution is required; singleton
       ownership is well defined.
     - Stateless utilities or fixed-resource services.
   * - Pattern A
     - Instance-specific state is required; implementation is fixed.
     - PID controller, concrete PWM and encoder drivers.
   * - Pattern B
     - Backend or test substitution provides a meaningful separation.
     - Serial and motor driver interfaces.
   * - Explicit task context
     - An RTOS task needs state, resources or configuration.
     - Motor and communication tasks using the preceding patterns.

Pattern A is the default for stateful modules. Pattern B shall be
justified by documented consumer requirements, independent testing,
or interchangeable implementations; runtime selection is not mandatory.
An explicit task context is an application of state ownership rather
than an additional polymorphism pattern. A shared base structure shall
not be imposed on unrelated modules.

These examples describe the intended architecture, rather than asserting
that all existing components already conform.

Naming and Linkage
------------------

.. list-table::
   :header-rows: 1
   :widths: 45 55

   * - Element
     - Convention
   * - Instance type
     - ``ModuleName``
   * - Status enumeration type
     - ``ModuleNameStatus``
   * - Configuration structure
     - ``ModuleNameConfig``
   * - Algorithm parameters structure
     - ``ModuleNameParameters``
   * - Operations table type
     - ``ModuleNameOps``
   * - Context structure
     - ``ModuleNameContext``
   * - Enumeration constant
     - ``MODULE_NAME_CONSTANT``
   * - Public functions
     - ``ModuleName_Init``, ``ModuleName_Deinit``,
       ``ModuleName_Update``, ``ModuleName_Read``
   * - Private function
     - ``PascalCase``
   * - Variables, members and parameters
     - ``snake_case``
   * - Macros
     - ``UPPER_CASE``

User-defined types shall use PascalCase without the ``_t`` suffix.
Public names shall identify the owning module. Private functions and
data shall use internal linkage when external linkage is unnecessary.
Project-owned mutable state shall not be defined in public headers
(even as file-scope ``static`` definitions, which create separate
copies in each translation unit).

Configuration types represent operating settings; parameter types
represent algorithm or model values. Standard-library, vendor and
other externally defined names are exempt from these naming rules.

Composition, Ownership and Lifecycle
------------------------------------

Prefer composition over simulated inheritance. Inject dependencies
through typed instances, interface references or explicit task contexts.

The component owner shall provide storage and establish its lifetime.
Static or caller-provided storage is the default for long-lived
drivers and controllers. Dynamic allocation requires documented
justification, bounded resource use where necessary, and clearly
defined failure and release behavior.

Initialization shall:

* Validate required arguments and configuration before their use.
* Initialize all required state and establish lifecycle invariants.
* Report success or failure explicitly.
* Prevent normal operations before successful initialization.
* Define the state of the component after failed initialization,
  including cleanup or recovery responsibility.

The owner shall provide valid storage and any documented initial
representation required before initialization. An implementation shall
not read indeterminate fields to determine whether it is initialized.
Use a documented initial-state convention or initialization sequence.

Provide deinitialization for resources requiring explicit release,
or document the static lifetime. Define whether repeated initialization
and deinitialization are valid and prevent resource leaks, conflicting
configuration and access after release.

A receiving component borrows a reference unless ownership transfer
is explicitly documented. Instances shall not be copied or reset if
this would break resource ownership, references or lifecycle
invariants. A typed instance does not imply exclusive ownership of a
physical resource shared by several instances.

Document who allocates and owns each buffer, its capacity and actual
data length, whether it is copied or retained and the required
lifetime. Use const qualification for read-only inputs. Do not retain
pointers to expired storage.

Validation and Error Reporting
------------------------------

Public operations shall define preconditions, outputs, status semantics
and the behavior of failure paths. Operations that may fail shall
return explicit status or a well-defined result.

Validate applicable instance and context pointers, configuration
ranges, enumerated values, buffer pointers and lengths, initialization
state and required dispatch entries. Enforce component-specific
numerical constraints, such as valid sampling periods and divisors,
where relevant. A non-null pointer does not prove correct type,
lifetime, alignment or accessibility.

Use semantic types instead of undocumented numeric flags and validate
externally supplied values. Check hardware and RTOS return values
when failure affects correctness; do not silently report success for
unsupported configurations or failed operations. The component contract
defines output validity and state changes on failure.

Task Contexts and Concurrency
-----------------------------

Tasks requiring multiple dependencies or persistent state should use
an explicit typed context rather than unrelated global resources.

For example, a motor task context may reference its motor interface,
controller state, command queue and update period. The context shall
be initialized before the task can execute and shall remain valid
until the task no longer accesses it.

At FreeRTOS entry points, convert the provided context to its
documented type and validate required references before entering the
execution loop. Do not discard const qualification to make a task
parameter fit the RTOS API.

Neither abstraction pattern guarantees thread safety. Document
ownership, reentrancy, allowed execution contexts (task or ISR),
atomicity, and synchronization for shared state. Use suitable queues,
mutexes, semaphores, critical sections or supported atomic operations
as required by the execution context. ``volatile`` alone is not
synchronization. Hardware-independent public contracts shall not
require FreeRTOS merely because their implementations run in tasks.

Analyzability and MISRA C
-------------------------

Favor constructs with explicit control flow, dependencies, lifetime
and error behavior. Review pointer conversions and validity,
function-pointer compatibility, initialization, essential types,
integer conversions, const correctness, linkage, concurrency,
return values and inaccessible code.

The project shall identify the adopted MISRA C edition and amendments,
C language version, compiler and analysis-tool configuration, treatment
of third-party and generated code, and deviation approval process.
Deviations shall be documented, justified and approved. Structures,
function pointers and context pointers are not inherently evidence of
non-compliance; following this ADR or compiling without warnings does
not establish MISRA compliance.

Documentation and Verification
------------------------------

Under the organization established by ADR-003, each component shall
document its selected pattern, responsibilities, dependencies,
lifecycle, ownership, error behavior and concurrency in its own
folder under ``design/``. Component-specific requirements,
interface contracts, internal design and verification belong in
their respective files within that folder. Public declarations and
usage reference shall be generated from source using Doxygen and
integrated through ``api/``, rather than duplicated as manual API
reference.

Review and verification shall address, as applicable:

* Supported-toolchain compilation and static analysis.
* Public operations, initialization, failure paths and invalid inputs.
* Persistent state across successive operations.
* Independent instances and correct context dispatch.
* Backend substitution and equivalent observable contracts.
* Ownership, release, concurrency and task/ISR interactions.
* Component-specific behavioral and target hardware requirements.

The component verification document records the selected tests,
acceptance criteria and evidence. The historical audit is not
verification evidence for the current implementation.

Consequences
------------

Positive Consequences
~~~~~~~~~~~~~~~~~~~~~

* Consistent, explicit abstraction and naming conventions.
* Direct calls where polymorphism is unnecessary.
* Clear instance ownership, state and resource dependencies.
* Improved composition, substitutability and isolated testing.
* Better support for static analysis and future compliance assessment.
* One authoritative architectural standard rather than duplicated
  rules in a separate C abstraction standard.

Negative Consequences
~~~~~~~~~~~~~~~~~~~~~

* Additional effort to establish lifecycle and ownership contracts.
* Indirect calls introduce possible overhead and analysis complexity.
* C does not enforce all encapsulation, context-type or lifetime rules.
* Legacy modules require progressive migration and verification.
* Concurrent use and MISRA conformity require separate evidence.

Related Decisions
-----------------

* ADR-001: Firmware Layered Architecture.
* :ref:`adr_003`.
* :ref:`adr_004`.
* :ref:`adr_005`.

This ADR consolidates the reusable abstraction standard previously
recorded in LBF-ARCH-STD-001. Historical observations from
LBF-ARCH-AUD-001 inform the rationale but remain historical records,
not normative rules or a statement of current component conformity.
