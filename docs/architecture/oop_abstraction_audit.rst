
OOP Abstraction Architecture Audit
==================================

:Document ID: LBF-ARCH-AUD-001
:Version: 0.1
:Status: Initial audit
:Repository: littlebot_firmware
:Branch reviewed: main
:Review type: Static source-code inspection
:Related issue: #3 - Audit existing OOP emulation patterns
:Next activity: #4 - Define a standard C abstraction pattern

1. Purpose
----------

This document records the results of an architectural audit of the
object-oriented programming (OOP) emulation mechanisms currently used
in the Littlebot firmware.

The firmware is implemented in C and uses structures, function pointers,
and context pointers to organize state and operations into object-like
abstractions.

The purpose of this audit is to:

* Identify firmware modules that implement object-like abstractions.
* Describe the abstraction mechanisms currently employed.
* Evaluate consistency across the identified implementations.
* Identify state ownership, initialization, and dependency-management
  problems.
* Identify potential maintainability, portability, and verification risks.
* Identify preliminary concerns related to MISRA C guidelines.
* Establish a technical baseline for defining a standardized C abstraction
  pattern.

This document is an architectural assessment. It does not define the final
software architecture or prescribe the complete implementation of the
refactored modules. Those decisions belong to the subsequent design activity.

2. Scope
--------

2.1 Included modules
~~~~~~~~~~~~~~~~~~~~

The audit covers the following firmware components:

.. list-table::
   :header-rows: 1
   :widths: 25 35 40

   * - Component
     - Source files
     - Audit purpose
   * - Motor wrapper
     - ``motor_wrapper.h``, ``motor_wrapper.c``
     - Evaluate the existing object-like hardware abstraction.
   * - PID controller
     - ``pid_controller.h``, ``pid_controller.c``
     - Evaluate state management and operation interfaces.
   * - Serial wrapper
     - ``serial_wrapper.h``, ``serial_wrapper.c``
     - Evaluate function-pointer interfaces and hardware coupling.
   * - Motor controller task
     - ``task_motor_controller.c``
     - Evaluate instance creation and task context management.
   * - Communication task
     - ``task_communication.c``
     - Evaluate serial wrapper instantiation and resource ownership.
   * - Motor driver
     - ``motor.h``, ``motor.c``
     - Evaluate the underlying hardware driver interface.
   * - Encoder driver
     - ``encoder.h``, ``encoder.c``
     - Evaluate state ownership and interrupt-related data.

2.2 Exclusions
~~~~~~~~~~~~~~

The following activities are outside the scope of this initial audit:

* Complete MISRA C compliance assessment.
* Detailed verification of the FreeRTOS kernel or TivaWare libraries.
* Hardware timing and performance measurements.
* Functional verification of motor direction and encoder polarity.
* Implementation of the standardized abstraction pattern.
* Refactoring of the identified modules.

These activities should be addressed in subsequent engineering tasks.

2.3 Review limitations
~~~~~~~~~~~~~~~~~~~~~~

The assessment is based on static inspection of the public ``main`` branch
of the repository.

The review did not include:

* A build of the firmware.
* Execution on the TM4C123 microcontroller.
* Hardware-in-the-loop testing.
* Dynamic memory or stack analysis.
* Execution of a MISRA C static-analysis tool.
* Inspection of uncommitted local changes.

Consequently, findings describe source-level observations and potential
risks. Runtime behavior and complete MISRA compliance have not been
established.

3. Audit methodology
--------------------

The audit uses a qualitative inspection approach based on the following
criteria.

3.1 Abstraction structure
~~~~~~~~~~~~~~~~~~~~~~~~~

Evaluate how structures, function pointers, and context pointers are used
to represent an object-like software component.

The review considers:

* Definition of instance data.
* Association between data and operations.
* Use of context pointers.
* Encapsulation of implementation details.
* Separation between public interfaces and implementations.

3.2 Instance lifecycle
~~~~~~~~~~~~~~~~~~~~~~

Evaluate how instances are created, initialized, configured, and used.

The review considers:

* Initialization responsibilities.
* Argument validation.
* Initialization order.
* Multiple-instance support.
* Instance lifetime and ownership.
* Reinitialization behavior.

3.3 State management
~~~~~~~~~~~~~~~~~~~~

Evaluate the ownership and persistence of mutable state.

The review considers:

* Instance-specific state.
* Global and static mutable variables.
* State shared between tasks and interrupt handlers.
* Initialization of state variables.
* Data consistency and concurrency concerns.

3.4 Dependency management
~~~~~~~~~~~~~~~~~~~~~~~~~

Evaluate dependencies between abstraction modules and hardware-specific
implementations.

The review considers:

* Direct hardware-driver dependencies.
* Global peripheral access.
* Dependency injection or backend selection.
* Testability without physical hardware.
* Separation between application and driver layers.

3.5 Coding-standard considerations
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Identify design decisions that may affect future compliance with MISRA C.

The review considers:

* Pointer usage and conversions.
* Function-pointer declarations and invocation.
* Type safety.
* Initialization and uninitialized data.
* Global variables and linkage.
* Integer conversions.
* Function interfaces and error handling.
* Concurrency and data ownership.

The identification of a potential MISRA concern does not constitute a
formal violation report. Rule-level assessment requires the selected
MISRA C edition and a suitable static-analysis process.

4. Existing abstraction inventory
----------------------------------

The source inspection identified three modules that explicitly use
structures and function pointers to implement object-like abstractions.

4.1 Summary
~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 19 18 18 20 25

   * - Module
     - Instance structure
     - Function pointers
     - Context pointer
     - Preliminary assessment
   * - MotorWrapper
     - Yes
     - Yes
     - Yes
     - Object-like abstraction with hardware coupling.
   * - PidController
     - Yes
     - Yes
     - Yes
     - Object-like abstraction with incomplete state management.
   * - SerialWrapper
     - Yes
     - Yes
     - No
     - Incomplete instance abstraction; operations use global driver functions.

The motor and encoder drivers do not implement the same object-like
pattern. They are included because their global state and hardware
dependencies affect the design of the higher-level abstractions.

5. Detailed findings
--------------------

5.1 MotorWrapper
~~~~~~~~~~~~~~~~

Files:

* ``include/littlebot_firmware/motor_wrapper.h``
* ``src/motor_wrapper.c``

Description
^^^^^^^^^^^

The MotorWrapper module associates motor-specific data with a set of
operations through a C structure containing function pointers.

The current instance structure includes:

* Motor side.
* Motor direction.
* SetVelocity operation.
* GetVelocity operation.
* GetPosition operation.
* GetSide operation.

The operations receive a pointer to the MotorWrapper instance, allowing
them to access instance-specific information.

This is the most complete example of the current object-like abstraction
pattern in the repository.

Positive aspects
^^^^^^^^^^^^^^^^

* Instance data and operations are associated in a single structure.
* Operations receive an explicit context pointer.
* The implementation supports separate left and right motor instances.
* The public interface is separated from the implementation file.
* The structure does not require dynamic memory allocation.

Identified findings
^^^^^^^^^^^^^^^^^^^

**MOT-001 - Hardware initialization coupled to instance construction**

The ``MotorWrapperConstruct()`` function performs both instance
initialization and hardware configuration.

It calls the encoder configuration function and ``MotorConfigure()``
during construction.

This mixes two different responsibilities:

* Initialization of a software instance.
* Initialization of shared hardware peripherals.

Since the motor driver configures the PWM hardware for both motors,
calling the constructor for each motor instance may repeat peripheral
configuration.

The software instance lifecycle is therefore coupled to the hardware
initialization lifecycle.

**MOT-002 - Missing argument and state validation**

The constructor and operations do not validate the supplied context
pointer.

The constructor also does not explicitly reject unsupported motor-side
values.

In the current implementation, any side other than ``LEFT`` follows the
right-side path in several operations.

This can hide invalid configuration values.

**MOT-003 - Function pointers duplicated in every instance**

Each instance stores the same set of function pointers.

The function implementations are identical for all motor instances.

This introduces repeated function-pointer storage and makes the
instance structure larger than necessary.

A shared immutable operations table may be considered if the final
architecture requires runtime operation selection.

**MOT-004 - Hardware driver dependency**

The wrapper directly calls the motor and encoder driver APIs.

This makes the module dependent on the TM4C123 hardware implementation
and complicates isolated unit testing.

**MOT-005 - Direction representation requires clarification**

The implementation uses integer values for motor side and direction.

The motor driver and encoder driver define their own direction constants.

The mapping between the wrapper's direction state and the driver
arguments is not expressed through a single strongly typed interface.

The physical direction behavior should be verified on hardware before
changing the existing mapping.

Preliminary assessment
^^^^^^^^^^^^^^^^^^^^^^

The MotorWrapper module provides a useful example of a stateful
object-like abstraction.

Its main weaknesses concern initialization responsibilities,
argument validation, hardware coupling, and the storage of identical
function pointers in every instance.

It should be retained as a candidate for refactoring, but its current
implementation should not be treated as the reference architecture.

5.2 PidController
~~~~~~~~~~~~~~~~~

Files:

* ``include/littlebot_firmware/pid_controller.h``
* ``src/pid_controller.c``

Description
^^^^^^^^^^^

The PID controller uses a structure to store its gains, maximum speed,
sampling period, and function pointers.

The operations receive a pointer to the controller instance.

The module therefore follows the same general structure as MotorWrapper.

Positive aspects
^^^^^^^^^^^^^^^^

* Controller parameters are grouped in an instance structure.
* Operations receive an explicit context pointer.
* The interface supports multiple controller instances at the structural
  level.
* The implementation is independent of direct hardware register access.

Identified findings
^^^^^^^^^^^^^^^^^^^

**PID-001 - Controller state is not persistent**

The ``fcController()`` function declares the integral accumulator and
previous error as local variables:

* ``i``
* ``last_erro``

Both variables are initialized to zero every time the function is called.

Consequently, the integral and derivative calculations do not retain
their state between control cycles.

This prevents the implementation from behaving as a conventional
discrete-time PID controller with persistent integral and derivative
history.

The state should be associated with the controller instance.

**PID-002 - Incomplete instance initialization**

The constructor initializes the gains, sampling period, and function
pointers.

However, it does not initialize ``max_speed_``.

The controller uses this member as a divisor.

Calling the controller before setting a valid maximum speed may result
in division by zero or use of an indeterminate value.

**PID-003 - Missing input validation**

The constructor and controller operations do not validate their
arguments.

Potentially invalid conditions include:

* Null instance pointer.
* Zero or negative sampling period.
* Zero maximum speed.
* Invalid controller parameters.
* Non-finite floating-point inputs.

The final validation requirements should be defined according to the
controller's intended operating range.

**PID-004 - Implicit output constraints**

The controller clamps its output to the interval [0, 1].

This may be appropriate for normalized motor commands, but the output
range is embedded in the implementation rather than represented as
explicit controller configuration.

The intended saturation behavior and its relationship with motor
direction should be documented.

**PID-005 - Function pointers provide limited current benefit**

The module currently exposes one implementation of each operation.

There is no evident requirement for runtime selection between different
PID algorithms.

A direct stateful C module interface may therefore be simpler and more
appropriate than storing function pointers in every controller instance.

Preliminary assessment
^^^^^^^^^^^^^^^^^^^^^^

The PID controller is a good candidate for the default stateful C module
pattern.

Its state should be fully represented in the instance structure, while
its operations can be exposed as ordinary functions receiving a typed
context pointer.

The current implementation also requires functional correction and
verification independently of the architectural refactoring.

5.3 SerialWrapper
~~~~~~~~~~~~~~~~~

Files:

* ``include/littlebot_firmware/serial_wrapper.h``
* ``src/serial_wrapper.c``

Description
^^^^^^^^^^^

SerialWrapper defines a structure containing three function pointers:

* Read
* Write
* Printf

The constructor configures the UART peripheral and assigns the
corresponding functions to the instance.

Unlike MotorWrapper and PidController, the serial operations do not
receive a pointer to the instance.

Positive aspects
^^^^^^^^^^^^^^^^

* The serial operations are grouped in a structure.
* The module provides a higher-level interface over the UART driver.
* UART configuration is hidden from the task-level application code.

Identified findings
^^^^^^^^^^^^^^^^^^^

**SER-001 - Missing instance context in operations**

The function-pointer types do not receive a SerialWrapper context pointer.

For example, ``ptfRead`` receives only a message buffer.

Consequently, an operation cannot identify which serial instance it
should operate on.

The current structure therefore groups function pointers but does not
provide independent instance behavior.

**SER-002 - Global hardware dependency**

The operation implementations call global UART driver functions.

The selected UART peripheral is not associated with an individual
SerialWrapper instance.

This limits the abstraction's ability to represent multiple independent
serial interfaces.

**SER-003 - Hardware initialization coupled to construction**

The constructor calls ``UartPortConfigure()`` directly.

This couples the software wrapper's initialization to hardware
configuration and makes it difficult to instantiate a test implementation.

**SER-004 - Inconsistent interface semantics**

The serial operations use different return conventions.

Read returns an integer status or result, while Write and Printf return
no status.

This makes error reporting and operation contracts inconsistent.

**SER-005 - Character buffer interface**

The interface uses mutable ``char *`` pointers for both read and write
operations.

The distinction between input buffers and output buffers is not
explicitly represented through const qualification.

The buffer capacity and actual number of bytes transferred are also
not consistently represented in the interface.

Preliminary assessment
^^^^^^^^^^^^^^^^^^^^^^

SerialWrapper is an incomplete object-like abstraction.

It is a strong candidate for a function-pointer interface because
different serial backends or mock implementations may be useful.

However, the current implementation does not provide instance-specific
dispatch or independent backend selection.

A standardized interface should associate each operation with a
well-defined context and provide consistent status reporting.

6. Supporting architectural findings
-------------------------------------

The following components are not themselves object-like abstractions,
but their current implementation affects the reliability and
consistency of the higher-level modules.

6.1 Motor and encoder drivers
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Files:

* ``include/littlebot_drivers/motor.h``
* ``src/littlebot_drivers/motor.c``
* ``include/littlebot_drivers/encoder.h``
* ``src/littlebot_drivers/encoder.c``

**DRV-001 - Global hardware-oriented interfaces**

The motor and encoder drivers expose global functions rather than
instance-based interfaces.

This is not necessarily an architectural defect.

For peripherals that have a fixed hardware mapping, a direct C driver
interface can be simpler and more appropriate than an object-like
abstraction.

However, hardware configuration and mutable state should have clearly
defined ownership.

**DRV-002 - State variables defined in a header**

The encoder header defines several variables with ``static`` storage
duration:

* ``ui32EncoderVelRight``
* ``ui32EncoderVelLeft``
* ``ui32EncoderPosRight``
* ``ui32EncoderPosLeft``

Because these definitions are in a header, each translation unit
including the header receives its own internal-linkage copy.

The encoder implementation accesses its own copies, while other
translation units receive separate copies.

These variables should be owned by the implementation file and exposed
through the driver interface only when necessary.

**DRV-003 - Interrupt and task data-sharing requirements**

The encoder interrupt handlers update velocity and position values,
while other firmware components read these values.

The data-sharing mechanism and access guarantees should be explicitly
documented.

The use of ``volatile`` alone does not guarantee atomicity or provide
complete synchronization between interrupt and task contexts.

The appropriate access mechanism must be evaluated for the target
processor and the actual data-access requirements.

**DRV-004 - Hardware dependencies exposed through public headers**

The motor and encoder headers include several TivaWare driver and
hardware-specific headers.

This increases the dependency footprint of modules that include the
driver interfaces.

The final architecture should evaluate whether hardware-specific
includes can be restricted to implementation files or dedicated
hardware configuration headers.

6.2 Motor controller task
~~~~~~~~~~~~~~~~~~~~~~~~~

File:

* ``src/task_motor_controller.c``

The motor controller task creates a MotorWrapper and a PidController
instance locally within the task function.

The MotorWrapper is initialized when the task starts.

The task receives its motor-side configuration through ``pvParameters``
and converts it to a pointer to an 8-bit integer.

Identified findings:

**TASK-001 - Task configuration represented by a primitive pointer**

The task receives only the motor-side value.

This is sufficient for the current configuration but does not scale
well if additional task-specific configuration or object references
are introduced.

A dedicated task context structure may be more appropriate.

**TASK-002 - Pointer qualification at the FreeRTOS boundary**

The task initialization function passes the addresses of constant
motor-side variables through the FreeRTOS ``void *`` parameter.

The explicit conversion to ``void *`` removes the const qualification.

The API boundary and the lifetime and mutability of the task
configuration should be reviewed.

**TASK-003 - Global resource dependencies**

The task accesses queues, a logger semaphore, and the console instance
through external global declarations.

These dependencies are not represented explicitly in a task context.

This makes isolated testing and dependency analysis more difficult.

**TASK-004 - Incomplete error handling for task configuration**

The task initialization switch does not include a default branch.

An unsupported motor-side value may therefore reach the function's
success return path without creating a task.

The initialization interface should explicitly report invalid
configuration values.

**TASK-005 - Controller integration incomplete**

The PID controller instance is declared but its initialization and
control operation are commented out.

The task currently sends the received command directly to the motor
wrapper.

The intended motor-control architecture should be clarified before
the PID refactoring is considered complete.

6.3 Communication task
~~~~~~~~~~~~~~~~~~~~~~

File:

* ``src/task_communication.c``

The communication task creates a local SerialWrapper instance and
configures it for the data-stream UART.

The console is accessed through an external global SerialWrapper
instance.

Identified findings:

**COMM-001 - Multiple serial access patterns**

The communication task uses a local Bluetooth SerialWrapper instance
and a global console instance.

These two instances do not provide the same level of instance
independence because the underlying operations use global UART
functions.

**COMM-002 - Implicit resource ownership**

The task configures the UART through the SerialWrapper constructor.

The ownership of peripheral initialization and the responsibility
for preventing conflicting configurations are not explicitly defined.

**COMM-003 - Task and hardware dependencies are coupled**

The communication task directly depends on the serial wrapper,
UART configuration, FreeRTOS queues, and nanopb message structures.

The final architecture should distinguish communication protocol
processing from serial transport operations.

7. Cross-module consistency assessment
---------------------------------------

The three object-like modules use different approaches to associate
state and operations.

.. list-table::
   :header-rows: 1
   :widths: 27 24 24 25

   * - Design characteristic
     - MotorWrapper
     - PidController
     - SerialWrapper
   * - Instance structure
     - Yes
     - Yes
     - Yes
   * - Function pointers
     - Yes
     - Yes
     - Yes
   * - Typed context passed to operations
     - Yes
     - Yes
     - No
   * - Instance-specific state
     - Yes
     - Yes, but incomplete
     - No meaningful operational state
   * - Hardware dependency
     - Direct
     - None
     - Direct
   * - Initialization side effects
     - Hardware configuration
     - Parameter assignment
     - Hardware configuration
   * - Operation validation
     - Not implemented
     - Not implemented
     - Not implemented
   * - Consistent error reporting
     - No
     - No
     - No
   * - Multiple independent instances
     - Structurally supported
     - Structurally supported
     - Not supported by current operations

7.1 Main architectural inconsistencies
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The following inconsistencies are considered the most important
architectural issues:

* Function pointers are not consistently associated with an instance
  context.
* Instance structures do not consistently represent all persistent
  state.
* Hardware initialization is mixed with software instance construction.
* There is no common initialization or error-reporting convention.
* Function pointers are used even where a direct C interface may be
  sufficient.
* Dependencies on global resources are not consistently represented.
* Input validation is not consistently performed.
* Naming conventions and public interfaces differ between modules.

8. Preliminary MISRA C considerations
-------------------------------------

The current implementation should be evaluated against the MISRA C
edition formally selected by the project.

This section records design areas that require attention during that
assessment. It is not a declaration of formal MISRA compliance or
non-compliance.

8.1 Pointer and function-pointer usage
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The use of function pointers is not inherently incompatible with MISRA C.

However, their declarations, initialization, invocation, and target
validity must be controlled.

The audit identified the following concerns:

* Function pointers are stored in instance structures without a common
  initialization contract.
* Serial operations do not receive a context pointer.
* The FreeRTOS task boundary includes an explicit pointer conversion
  that removes const qualification.
* Null context pointers are not checked by the object-like operations.
* The validity of function-pointer members is not checked before use.

8.2 Initialization and state
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The audit identified state-management concerns:

* PID integral and derivative history are not persistent.
* PID maximum speed is not initialized by its constructor.
* Motor and serial constructors perform hardware side effects.
* Encoder state variables are defined in a public header.
* Invalid initialization parameters are not consistently rejected.

8.3 Type safety
~~~~~~~~~~~~~~~

The implementation uses integer types for motor side and direction.

The project should evaluate using enumerated types for semantic values
and explicitly validating values received through external interfaces.

Conversions between integer types, floating-point values, and pointers
should be reviewed.

8.4 Concurrency and shared resources
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The encoder interrupt handlers update data consumed by task-level
functions.

The project should document:

* Which execution context owns each variable.
* Whether concurrent access is possible.
* Whether access is atomic on the target architecture.
* Whether critical sections or another synchronization mechanism are
  required.
* Whether peripheral operations can be called from multiple tasks.

8.5 Compliance process
~~~~~~~~~~~~~~~~~~~~~~

The project should establish:

* The exact MISRA C edition used as the compliance baseline.
* The C language version and compiler configuration.
* The static-analysis tool and configuration.
* The process for recording and approving deviations.
* The treatment of third-party and generated source code.
* The evidence required to close a MISRA-related finding.

A compiler warning-free build must not be treated as proof of MISRA
compliance.

9. Consolidated findings and priorities
---------------------------------------

The following table consolidates the findings identified during the
audit.

Priority definitions:

* **High:** Potential functional defect, invalid state, or significant
  architectural risk.
* **Medium:** Inconsistent abstraction, maintainability, testability, or
  compliance concern.
* **Low:** Improvement that can be addressed as part of standardization.

.. list-table::
   :header-rows: 1
   :widths: 12 17 43 13 15

   * - ID
     - Component
     - Finding
     - Priority
     - Follow-up
   * - MOT-001
     - MotorWrapper
     - Hardware initialization coupled to construction.
     - Medium
     - Issue #4/#6
   * - MOT-002
     - MotorWrapper
     - Missing argument and state validation.
     - High
     - Issue #4/#6
   * - MOT-003
     - MotorWrapper
     - Function pointers duplicated in instances.
     - Low
     - Issue #4
   * - MOT-004
     - MotorWrapper
     - Direct hardware-driver dependency.
     - Medium
     - Issue #4/#6
   * - MOT-005
     - MotorWrapper
     - Direction representation requires clarification.
     - Medium
     - Issue #6/#7
   * - PID-001
     - PidController
     - Integral and derivative state is not persistent.
     - High
     - Issue #6/#7
   * - PID-002
     - PidController
     - Maximum speed is not initialized by the constructor.
     - High
     - Issue #6
   * - PID-003
     - PidController
     - Missing input validation.
     - High
     - Issue #4/#6
   * - PID-004
     - PidController
     - Output saturation behavior is implicit.
     - Medium
     - Issue #4/#6
   * - PID-005
     - PidController
     - Function pointers provide limited current benefit.
     - Low
     - Issue #4
   * - SER-001
     - SerialWrapper
     - Operations do not receive instance context.
     - High
     - Issue #4/#5
   * - SER-002
     - SerialWrapper
     - Global hardware dependency.
     - Medium
     - Issue #4/#5
   * - SER-003
     - SerialWrapper
     - Hardware initialization coupled to construction.
     - Medium
     - Issue #4/#5
   * - SER-004
     - SerialWrapper
     - Inconsistent operation return conventions.
     - Medium
     - Issue #4/#5
   * - SER-005
     - SerialWrapper
     - Buffer interface lacks consistent const and capacity semantics.
     - Medium
     - Issue #4/#5
   * - DRV-001
     - Drivers
     - Global hardware-oriented interfaces require ownership documentation.
     - Low
     - Issue #4/#6
   * - DRV-002
     - Encoder
     - State variables defined in a header.
     - High
     - Issue #6
   * - DRV-003
     - Encoder
     - Interrupt/task data-sharing guarantees are undocumented.
     - High
     - Issue #6/#7
   * - DRV-004
     - Drivers
     - Hardware dependencies exposed through public headers.
     - Medium
     - Issue #4/#6
   * - TASK-001
     - Motor task
     - Task configuration represented by a primitive pointer.
     - Medium
     - Issue #4/#6
   * - TASK-002
     - Motor task
     - Pointer qualification at FreeRTOS boundary requires review.
     - Medium
     - Issue #6
   * - TASK-003
     - Motor task
     - Global task dependencies are not explicit.
     - Medium
     - Issue #4/#6
   * - TASK-004
     - Motor task
     - Invalid side configuration may return success.
     - High
     - Issue #6/#7
   * - TASK-005
     - Motor task
     - PID integration is incomplete.
     - Medium
     - Issue #6/#7
   * - COMM-001
     - Communication task
     - Multiple serial access patterns.
     - Medium
     - Issue #5/#6
   * - COMM-002
     - Communication task
     - Peripheral initialization ownership is unclear.
     - Medium
     - Issue #4/#6
   * - COMM-003
     - Communication task
     - Protocol and transport dependencies are coupled.
     - Medium
     - Issue #4/#6

10. Architectural recommendations
---------------------------------

Based on the findings, the following recommendations should guide
the next design activity.

10.1 Establish two supported abstraction patterns
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The project should distinguish between two patterns.

**Pattern A - Stateful C module**

This should be the default for modules that need instance-specific
state but do not require runtime operation selection.

Characteristics:

* Explicit instance structure.
* Typed context pointer passed to operations.
* Ordinary C functions.
* Explicit initialization.
* No mandatory function pointers.
* No dynamic memory allocation.

The PID controller is a candidate for this pattern.

**Pattern B - Function-pointer interface**

This should be used only when runtime implementation selection,
hardware backend substitution, or test substitution provides a
demonstrable benefit.

Characteristics:

* Explicit instance structure.
* Typed context pointer.
* Well-defined operations table.
* Function pointers with exact prototypes.
* Immutable operations table where applicable.
* Explicit initialization and validation.
* Consistent operation status reporting.

The serial interface is a candidate for this pattern.

10.2 Separate software initialization from hardware initialization
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Constructors or initialization functions should initialize software
instance state.

Peripheral initialization should have an explicitly defined owner.

The architecture should prevent repeated or conflicting peripheral
configuration when multiple software instances use the same hardware.

10.3 Make instance state explicit
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

All persistent state required by an instance should be represented
in its context structure.

The PID controller should store its integral accumulator and previous
error in the controller instance.

Shared hardware state should remain in the driver implementation
unless there is a specific reason to expose it.

10.4 Define ownership and lifetime
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The architecture should document:

* Which task owns each instance.
* Whether instances can be shared between tasks.
* Whether operations are reentrant.
* How interrupt handlers interact with shared data.
* How long context pointers remain valid.

10.5 Define consistent interfaces
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The standard should establish conventions for:

* Type and function naming.
* Initialization functions.
* Operation parameters.
* Status and error types.
* Const qualification.
* Argument validation.
* Function-pointer declarations.
* Memory allocation.
* Documentation and testing.

10.6 Establish MISRA C assessment criteria
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The standardization activity should select a specific MISRA C edition
and define a repeatable compliance process.

The project should distinguish between:

* Application source code.
* Hardware-specific integration code.
* Third-party libraries.
* Generated source code.

Any deviations should be justified, recorded, and reviewed.

11. Recommended follow-up activities
------------------------------------

The audit findings should be used as inputs to the remaining issues in
the firmware refactoring work.

.. list-table::
   :header-rows: 1
   :widths: 15 35 50

   * - Issue
     - Activity
     - Expected use of audit results
   * - #4
     - Define a standard C abstraction pattern
     - Establish the two abstraction patterns, lifecycle rules,
       naming conventions, memory ownership, and MISRA policy.
   * - #5
     - Implement a reference abstraction
     - Use SerialWrapper as the candidate for validating the
       function-pointer interface pattern.
   * - #6
     - Refactor existing firmware modules
     - Apply the approved patterns to PID, motor wrapper, tasks,
       and supporting driver interfaces.
   * - #7
     - Verify and document the refactored architecture
     - Verify functional behavior, concurrency, coding-standard
       findings, and documentation consistency.

12. Audit conclusion
--------------------

The Littlebot firmware already uses structures and function pointers
to introduce object-like organization in selected modules.

However, these mechanisms have evolved independently and do not
currently follow a common abstraction contract.

The audit identified three principal abstraction implementations:

* MotorWrapper, which provides instance-specific operations but couples
  software construction to hardware initialization.
* PidController, which uses an instance structure but does not preserve
  all required controller state between calls.
* SerialWrapper, which groups operations but does not provide
  instance-specific context to its function pointers.

The supporting driver and task implementations also reveal issues
related to state ownership, hardware dependencies, pointer handling,
and resource initialization.

The most important conclusion is that the firmware does not need a
universal object-oriented mechanism.

Instead, it should adopt a small set of explicit C abstraction
patterns, using ordinary functions and typed context structures by
default, and function-pointer interfaces only where they provide a
clear architectural benefit.

The findings in this document establish the baseline for Issue #4:
Define a standard C abstraction pattern.

13. References
--------------

Repository:

* `littlebot_firmware <https://github.com/NestorDP/littlebot_firmware>`_

Relevant source files:

* `MotorWrapper header <https://github.com/NestorDP/littlebot_firmware/blob/main/include/littlebot_firmware/motor_wrapper.h>`_
* `MotorWrapper implementation <https://github.com/NestorDP/littlebot_firmware/blob/main/src/motor_wrapper.c>`_
* `PID controller header <https://github.com/NestorDP/littlebot_firmware/blob/main/include/littlebot_firmware/pid_controller.h>`_
* `PID controller implementation <https://github.com/NestorDP/littlebot_firmware/blob/main/src/pid_controller.c>`_
* `SerialWrapper header <https://github.com/NestorDP/littlebot_firmware/blob/main/include/littlebot_firmware/serial_wrapper.h>`_
* `SerialWrapper implementation <https://github.com/NestorDP/littlebot_firmware/blob/main/src/serial_wrapper.c>`_
* `Motor controller task <https://github.com/NestorDP/littlebot_firmware/blob/main/src/task_motor_controller.c>`_
* `Communication task <https://github.com/NestorDP/littlebot_firmware/blob/main/src/task_communication.c>`_
* `Motor driver header <https://github.com/NestorDP/littlebot_firmware/blob/main/include/littlebot_drivers/motor.h>`_
* `Motor driver implementation <https://github.com/NestorDP/littlebot_firmware/blob/main/src/littlebot_drivers/motor.c>`_
* `Encoder driver header <https://github.com/NestorDP/littlebot_firmware/blob/main/include/littlebot_drivers/encoder.h>`_
* `Encoder driver implementation <https://github.com/NestorDP/littlebot_firmware/blob/main/src/littlebot_drivers/encoder.c>`_

Coding standard:

* `MISRA C <https://misra.org.uk/misra-c/>`_
