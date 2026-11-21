C Abstraction Standard
============================================

:Document ID: LBF-ARCH-STD-001
:Version: 0.1
:Status: Proposed
:Scope: Littlebot Firmware
:Document Type: Software Architecture Standard

1. Purpose
----------

This document defines a standard approach for implementing modular,
stateful, and reusable software components in the Littlebot firmware
using the C programming language.

The firmware currently uses structures, function pointers, and context
pointers to implement object-oriented programming (OOP) concepts.
Although these techniques can provide useful encapsulation and
polymorphism, their inconsistent application can increase complexity,
make software behavior difficult to analyze, and introduce unnecessary
dependencies.

This standard establishes common guidelines for:

* Encapsulating module state.
* Defining module interfaces.
* Managing object-like instance lifecycles.
* Using function pointers and context pointers.
* Handling errors and initialization.
* Managing memory and hardware dependencies.
* Supporting concurrent execution under FreeRTOS.
* Improving code analyzability and maintainability.

The objective is not to reproduce an object-oriented language in C.
Instead, the objective is to establish simple, predictable, and
maintainable abstractions using the facilities of standard C.

2. Scope
--------

This standard applies to firmware modules that implement reusable
software components through C structures and functions.

It is particularly relevant to:

* Hardware abstraction modules.
* Communication interfaces.
* Control algorithms.
* Sensor and actuator interfaces.
* RTOS task contexts.
* Software components that require interchangeable implementations.

It does not require every module to use an object-like abstraction.
Simple modules may continue to expose conventional C functions when
state encapsulation or runtime implementation substitution is not
necessary.

3. Design Principles
--------------------

All abstractions implemented in the firmware shall follow the principles
described below.

3.1. Explicit State Ownership
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Each stateful component shall have an identifiable owner.

State that belongs to a component should be stored in its instance
structure rather than in unrelated global variables or function-local
variables.

For example, a PID controller should retain its integral and previous
error values between successive update operations.

3.2. Explicit Dependencies
~~~~~~~~~~~~~~~~~~~~~~~~~~

Dependencies between software components shall be explicit.

A module should receive the resources or interfaces it requires instead
of depending unnecessarily on global variables or hidden hardware
state.

3.3. Explicit Lifecycle
~~~~~~~~~~~~~~~~~~~~~~

Each stateful component shall define how it is initialized and, where
applicable, deinitialized.

Initialization shall establish a valid and predictable initial state.
Operations shall not be executed on an instance that has not been
successfully initialized.

3.4. Static Memory Management by Default
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Static allocation shall be preferred for firmware components.

Dynamic memory allocation should only be introduced when there is a
documented architectural justification.

Instances should normally be allocated by their owner, such as a
containing module or FreeRTOS task.

3.5. Controlled Use of Function Pointers
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Function pointers shall only be used when they provide a concrete
architectural benefit, such as:

* Runtime selection of an implementation.
* Interchangeable hardware backends.
* A well-defined interface between independent modules.
* Test substitution or dependency injection.

Function pointers shall not be introduced merely to make conventional
module functions resemble methods of an object-oriented language.

3.6. Analyzability
~~~~~~~~~~~~~~~~~

The implementation shall favor constructs that make control flow,
dependencies, data ownership, and error handling easy to understand.

The design should support static analysis, unit testing, and compliance
assessment against the selected MISRA C edition.

4. Supported Abstraction Patterns
---------------------------------

Two primary abstraction patterns are defined by this standard.

Pattern A is the default approach for stateful modules. Pattern B is
intended for components that require interchangeable implementations.

4.1. Pattern A — Stateful C Module
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

4.1.1. Description
^^^^^^^^^^^^^^^^^^

A stateful C module encapsulates its internal state in a structure and
exposes operations through ordinary C functions.

The caller provides a pointer to the instance when invoking an operation.

Function pointers are not required.

This pattern is appropriate for components whose implementation is
known at compile time and does not require runtime polymorphism.

4.1.2. Example
^^^^^^^^^^^^^^

The following example illustrates a PID controller.

Header file:

.. code-block:: c

   #ifndef PID_CONTROLLER_H
   #define PID_CONTROLLER_H

   #include <stdint.h>

   typedef enum
   {
       PID_CONTROLLER_STATUS_OK = 0,
       PID_CONTROLLER_STATUS_INVALID_ARGUMENT,
       PID_CONTROLLER_STATUS_NOT_INITIALIZED
   } PidControllerStatus_t;

   typedef struct
   {
       float kp;
       float ki;
       float kd;
   } PidControllerParameters_t;

   typedef struct
   {
       PidControllerParameters_t parameters;
       float integral;
       float previous_error;
       uint8_t initialized;
   } PidController_t;

   PidControllerStatus_t PidController_Init(
       PidController_t * const self,
       const PidControllerParameters_t * const parameters);

   PidControllerStatus_t PidController_Update(
       PidController_t * const self,
       float setpoint,
       float measurement,
       float * const output);

   #endif

Implementation file:

.. code-block:: c

   #include "pid_controller.h"

   PidControllerStatus_t PidController_Init(
       PidController_t * const self,
       const PidControllerParameters_t * const parameters)
   {
       if ((self == NULL) || (parameters == NULL))
       {
           return PID_CONTROLLER_STATUS_INVALID_ARGUMENT;
       }

       self->parameters = *parameters;
       self->integral = 0.0F;
       self->previous_error = 0.0F;
       self->initialized = 1U;

       return PID_CONTROLLER_STATUS_OK;
   }

   PidControllerStatus_t PidController_Update(
       PidController_t * const self,
       float setpoint,
       float measurement,
       float * const output)
   {
       float error;

       if ((self == NULL) || (output == NULL))
       {
           return PID_CONTROLLER_STATUS_INVALID_ARGUMENT;
       }

       if (self->initialized == 0U)
       {
           return PID_CONTROLLER_STATUS_NOT_INITIALIZED;
       }

       error = setpoint - measurement;

       /*
        * PID calculation omitted for brevity.
        * State must be updated and retained in the instance.
        */

       self->previous_error = error;

       return PID_CONTROLLER_STATUS_OK;
   }

The example is illustrative. A production implementation must include
the complete control algorithm, numerical limits, and any required
anti-windup or output-saturation behavior.

4.1.3. Requirements
^^^^^^^^^^^^^^^^^^

Modules following Pattern A shall:

* Define an instance structure containing the component state.
* Provide an explicit initialization function.
* Receive the instance through a typed pointer.
* Avoid unnecessary global state.
* Validate input pointers and parameters.
* Define initialization and error states.
* Preserve state between operations when required by the algorithm.
* Avoid dynamic allocation unless justified.

4.2. Pattern B — Function-Pointer Interface
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

4.2.1. Description
^^^^^^^^^^^^^^^^^^

Pattern B defines an interface through a structure containing function
pointers.

It is intended for components that require interchangeable
implementations or runtime selection of an implementation.

The interface separates the operations expected by the caller from
the implementation that provides those operations.

An instance may also contain implementation-specific context.

The operations table should normally be shared and declared as
``const`` rather than duplicated in every instance.

4.2.2. Example
^^^^^^^^^^^^^^

The following example illustrates a generic serial interface.

Header file:

.. code-block:: c

   #ifndef SERIAL_PORT_H
   #define SERIAL_PORT_H

   #include <stddef.h>
   #include <stdint.h>

   typedef struct SerialPort SerialPort_t;

   typedef enum
   {
       SERIAL_PORT_STATUS_OK = 0,
       SERIAL_PORT_STATUS_INVALID_ARGUMENT,
       SERIAL_PORT_STATUS_NOT_INITIALIZED,
       SERIAL_PORT_STATUS_ERROR
   } SerialPortStatus_t;

   typedef struct
   {
       SerialPortStatus_t (*initialize)(SerialPort_t * const self);

       SerialPortStatus_t (*read)(
           SerialPort_t * const self,
           uint8_t * const buffer,
           size_t capacity,
           size_t * const bytes_read);

       SerialPortStatus_t (*write)(
           SerialPort_t * const self,
           const uint8_t * const buffer,
           size_t length);

   } SerialPortOps_t;

   struct SerialPort
   {
       const SerialPortOps_t * ops;
       void * context;
       uint8_t initialized;
   };

   SerialPortStatus_t SerialPort_Init(SerialPort_t * const self);

   SerialPortStatus_t SerialPort_Read(
       SerialPort_t * const self,
       uint8_t * const buffer,
       size_t capacity,
       size_t * const bytes_read);

   SerialPortStatus_t SerialPort_Write(
       SerialPort_t * const self,
       const uint8_t * const buffer,
       size_t length);

   #endif

The ``context`` pointer represents implementation-specific state. Its
use must be justified by the interface design. Where practical, a
typed context should be preferred over a generic ``void *`` pointer.

The following example illustrates an operations table:

.. code-block:: c

   static const SerialPortOps_t uart_serial_port_ops =
   {
       .initialize = UartSerialPort_Initialize,
       .read = UartSerialPort_Read,
       .write = UartSerialPort_Write
   };

The concrete UART implementation provides the functions referenced by
the operations table.

The generic interface should validate the instance, operations table,
and required function pointers before dispatching an operation.

4.2.3. Requirements
^^^^^^^^^^^^^^^^^^

Modules following Pattern B shall:

* Define a clear interface structure.
* Define a dedicated operations structure.
* Use a shared, immutable operations table whenever possible.
* Ensure that all required function pointers are valid before use.
* Define consistent function signatures and return semantics.
* Define ownership and lifecycle responsibilities.
* Document the meaning and ownership of the implementation context.
* Avoid unnecessary function-pointer indirection.
* Validate the instance before dispatching operations.

5. Pattern Selection
--------------------

The choice between Pattern A and Pattern B shall be based on actual
architectural requirements.

Use Pattern A when:

* The implementation is fixed at compile time.
* The component has internal state.
* The caller needs to operate on one or more instances.
* Runtime substitution is unnecessary.
* A conventional C interface is sufficient.

Use Pattern B when:

* Multiple implementations must satisfy the same interface.
* Runtime implementation selection is required.
* Hardware backends must be interchangeable.
* Test implementations need to substitute production implementations
  through the same interface.
* The interface provides a meaningful separation between the caller
  and the implementation.

The use of Pattern B shall be justified in the module documentation.

A common base structure or generic object model shall not be imposed
on unrelated modules.

6. Naming Conventions
---------------------

The following naming conventions shall be used consistently.

+-----------------------------+------------------------------------------+
| Element                     | Naming convention                        |
+=============================+==========================================+
| Instance structure         | ``ModuleName_t``                         |
+-----------------------------+------------------------------------------+
| Status enumeration         | ``ModuleNameStatus_t``                   |
+-----------------------------+------------------------------------------+
| Parameters structure       | ``ModuleNameParameters_t``               |
+-----------------------------+------------------------------------------+
| Operations structure       | ``ModuleNameOps_t``                      |
+-----------------------------+------------------------------------------+
| Initialization function    | ``ModuleName_Init``                      |
+-----------------------------+------------------------------------------+
| Deinitialization function  | ``ModuleName_Deinit``                    |
+-----------------------------+------------------------------------------+
| Update operation           | ``ModuleName_Update``                    |
+-----------------------------+------------------------------------------+
| Read operation             | ``ModuleName_Read``                      |
+-----------------------------+------------------------------------------+
| Write operation            | ``ModuleName_Write``                     |
+-----------------------------+------------------------------------------+

Public functions and types shall use the module prefix to avoid naming
collisions and clarify ownership.

Private functions and variables should have internal linkage where
appropriate.

7. Instance Lifecycle and Ownership
------------------------------------

7.1. Instance Allocation
~~~~~~~~~~~~~~~~~~~~~~~~

The component owner shall be responsible for allocating the instance.

Static allocation is preferred for long-lived firmware components.

For example, a FreeRTOS task may own a controller instance that is
created before the task enters its execution loop.

7.2. Initialization
~~~~~~~~~~~~~~~~~~~

Initialization functions shall:

* Validate the instance pointer.
* Validate required configuration parameters.
* Initialize all internal state.
* Establish a valid initial state.
* Return an explicit status.
* Avoid leaving an instance partially initialized without reporting
  failure.

7.3. Deinitialization
~~~~~~~~~~~~~~~~~~~~~

A deinitialization function should be provided when the component owns
resources that require explicit release.

Examples include:

* Peripheral resources.
* RTOS synchronization objects.
* DMA resources.
* External resources acquired during initialization.

The component documentation shall clarify whether deinitialization is
required or whether the instance has a static lifetime.

7.4. Ownership
~~~~~~~~~~~~~~

The owner of an instance shall be responsible for its lifetime.

A module receiving a pointer to an instance shall not assume ownership
unless this is explicitly documented.

The ownership model shall be documented for shared resources and
hardware peripherals.

8. Function-Pointer Policy
--------------------------

Function pointers shall be introduced only when they provide a clear
benefit.

The following practices are recommended:

* Use typed function signatures.
* Use a shared ``const`` operations table.
* Validate function pointers before invocation.
* Avoid unnecessary function-pointer storage in each instance.
* Document the implementation selected by each operations table.
* Avoid casting between incompatible function-pointer types.
* Avoid function-pointer conversions that are not required by the
  architecture.

The use of function pointers shall not obscure the execution flow or
make static analysis unnecessarily difficult.

9. Error Handling and Validation
---------------------------------

Public module operations shall define their error behavior.

Functions that may fail should return an explicit status or another
well-defined result.

The implementation shall validate:

* Instance pointers.
* Required input pointers.
* Configuration parameters.
* Buffer pointers and capacities.
* Initialization state.
* Function pointers in operations tables.
* Hardware or peripheral operation results.

Functions shall not silently ignore errors that may affect the
correctness of the system.

Return values from hardware drivers and RTOS services shall be checked
where their failure can affect system behavior.

10. Memory Management
---------------------

Static allocation shall be the default memory-management strategy.

Dynamic allocation should be avoided in components with deterministic
execution or memory requirements unless there is a documented reason
for its use.

The design shall make clear:

* Who allocates each instance.
* Who owns each buffer.
* Whether a component retains pointers passed to its operations.
* Whether buffers are copied or referenced.
* The lifetime required for referenced memory.

Buffer interfaces shall specify capacity and length explicitly.

11. Hardware Abstraction and Dependencies
-----------------------------------------

Software components should not unnecessarily combine application
logic with hardware initialization.

The following responsibilities should be separated where appropriate:

* Application-level behavior.
* Hardware-independent component logic.
* Hardware driver operations.
* Board-specific configuration.
* RTOS integration.

A wrapper should not independently initialize a hardware peripheral
when that peripheral is already owned and initialized by another
module.

The ownership of hardware resources shall be explicit.

For example, a serial abstraction should clarify whether it owns UART
configuration or merely uses an already initialized UART driver.

12. FreeRTOS Task Contexts and Concurrency
------------------------------------------

FreeRTOS tasks should use explicit context structures when they require
multiple configuration parameters or state variables.

Task context structures should group related resources and make
ownership clear.

Example:

.. code-block:: c

   typedef struct
   {
       MotorWrapper_t * motor;
       PidController_t * controller;
       uint32_t update_period_ticks;
   } MotorTaskContext_t;

The task context shall be initialized before the task starts.

The task should validate its context pointer and required resources
before entering its main execution loop.

Concurrency requirements shall be documented whenever component state
is accessed from multiple tasks or from both task and interrupt
contexts.

The implementation shall use appropriate synchronization mechanisms,
such as:

* FreeRTOS queues.
* Mutexes.
* Semaphores.
* Critical sections.
* Atomic operations where supported and appropriate.

The ``volatile`` qualifier alone shall not be considered a
synchronization mechanism.

The design shall consider data ownership, atomicity, execution
context, and the possibility of concurrent access.

13. MISRA C Considerations
--------------------------

The implementation shall be developed with consideration for the
MISRA C guidelines adopted by the project.

The specific MISRA C edition, amendments, compiler configuration, and
static-analysis tool configuration shall be defined by the project.

The use of structures, function pointers, and context pointers is not,
by itself, evidence of non-compliance.

However, these constructs shall be reviewed against the applicable
MISRA rules and the project's documented deviations.

Particular attention should be given to:

* Pointer validity and object lifetime.
* Pointer conversions and type compatibility.
* Function-pointer declarations and invocations.
* Initialization of structures.
* Integer conversions and essential types.
* Const correctness.
* Shared data and concurrency.
* Function interfaces and return values.
* Unused or inaccessible code.

Any required deviation shall be documented, justified, and approved
according to the project's compliance process.

Following this standard does not establish MISRA compliance by itself.
Compliance must be assessed using the selected edition and an
appropriate verification process.

14. Documentation Requirements
------------------------------

Each reusable abstraction shall document:

* Purpose and responsibilities.
* Public types and interfaces.
* Instance ownership and lifecycle.
* Initialization requirements.
* Operation behavior.
* Return values and error conditions.
* Dependencies on other modules.
* Hardware and RTOS dependencies.
* Concurrency requirements.
* Buffer ownership and memory requirements.

The documentation shall distinguish public interfaces from private
implementation details.

Doxygen comments should be provided for public functions and types
according to the firmware documentation conventions.

15. Verification Requirements
-----------------------------

Each abstraction shall be verified according to its responsibilities.

Verification should include:

* Compilation with the project's supported toolchain.
* Static analysis.
* Unit tests for public operations.
* Invalid-argument tests.
* Initialization and lifecycle tests.
* Error-path tests.
* Tests for multiple independent instances where applicable.
* Tests for implementation substitution when Pattern B is used.
* Concurrency tests where shared state is present.

Hardware-dependent modules should use appropriate test doubles or
hardware-in-the-loop testing when necessary.

The verification strategy shall be documented for each module.

16. Preliminary Application to Existing Modules
------------------------------------------------

The following table provides an initial mapping of the existing
firmware components to the proposed abstraction patterns.

+-------------------------+----------------------+--------------------------+
| Component               | Proposed pattern    | Rationale                |
+=========================+======================+==========================+
| ``PidController``       | Pattern A            | Stateful control         |
|                         |                      | algorithm with a fixed   |
|                         |                      | implementation.          |
+-------------------------+----------------------+--------------------------+
| ``MotorWrapper``        | Pattern A            | Stateful motor interface |
|                         |                      | with no established need |
|                         |                      | for runtime substitution.|
+-------------------------+----------------------+--------------------------+
| ``SerialWrapper``       | Pattern B            | Potentially interchangeable|
|                         |                      | serial implementations   |
|                         |                      | and transport backends.  |
+-------------------------+----------------------+--------------------------+
| Motor and encoder       | Conventional C API   | Hardware driver          |
| drivers                 |                      | interfaces should remain |
|                         |                      | direct and explicit.     |
+-------------------------+----------------------+--------------------------+
| Motor and communication| Explicit task        | Task-specific state and  |
| tasks                   | context              | dependencies should be   |
|                         |                      | grouped and owned clearly.|
+-------------------------+----------------------+--------------------------+

This mapping is preliminary and shall be reviewed during implementation.

In particular, the use of Pattern B for ``SerialWrapper`` should be
confirmed against the actual requirement for multiple interchangeable
serial backends.

The decision to introduce an abstraction should not be based solely
on the fact that a module currently uses function pointers.

17. Acceptance Criteria
-----------------------

This standard is considered ready for adoption when:

* The supported abstraction patterns are clearly defined.
* The criteria for selecting each pattern are documented.
* Naming conventions are established.
* Instance ownership and lifecycle requirements are defined.
* Function-pointer usage is governed by explicit criteria.
* Error handling and validation requirements are defined.
* Memory-management requirements are documented.
* Hardware and RTOS dependencies are addressed.
* MISRA C considerations are documented without unsupported
  compliance claims.
* Documentation and verification requirements are established.
* Existing firmware modules have a preliminary pattern assignment.
* The standard has been reviewed and approved by the project maintainers.

18. References
--------------

* MISRA. *MISRA C: Guidelines for the use of the C language in
  critical systems*. The edition and amendments adopted by the project
  shall be specified separately.
* ISO/IEC 9899. *Programming Languages — C*.
* FreeRTOS documentation:
  https://www.freertos.org/
* Texas Instruments TivaWare documentation:
  https://www.ti.com/tool/SW-TM4C

19. Revision History
--------------------

+---------+------------+----------+-------------------------------+
| Version | Date       | Status   | Description                   |
+=========+============+==========+===============================+
| 0.1     | 2026-11-21 | Proposed | Initial specification draft.  |
+---------+------------+----------+-------------------------------+
