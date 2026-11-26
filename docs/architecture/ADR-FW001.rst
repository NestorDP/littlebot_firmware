ADR-XXXX: Firmware Layered Architecture and Hardware Abstraction
=================================================================

:Status: Proposed
:Date: 2026-11-26
:Decision scope: ``littlebot_firmware``
:Related documents: C Abstraction Standard (``LBF-ARCH-STD-001``), OOP Abstraction Audit (``LBF-ARCH-AUD-001``)

1. Context
----------

The Littlebot firmware currently organizes its software into three main architectural layers:

1. RTOS layer
2. Functionality layer
3. Hardware Abstraction Layer (HAL)

The HAL is further divided into hardware drivers and wrapper modules.

Although this organization provides an initial separation between application functionality and hardware-specific implementations, the current wrapper pattern does not consistently establish explicit interfaces between these components.

In particular, some wrappers primarily forward function calls to hardware drivers, while others combine hardware initialization, peripheral configuration, and application-facing functionality.

The serial communication implementation illustrates these limitations. The existing ``SerialWrapper`` exposes read, write, and formatted-print operations through function pointers, but its implementation depends directly on global UART driver functions. Additionally, message framing and transport-specific behavior are coupled to the UART driver.

This makes it difficult to substitute hardware implementations, independently test communication functionality, and maintain a clear separation between hardware access and application-level protocols.

A more explicit interface-based architecture is therefore required.

2. Decision
-----------

The firmware shall retain its three main architectural layers but adopt a clearer separation of responsibilities within the Hardware Abstraction Layer and the functionality layer.

The architecture shall distinguish between:

* **HAL interfaces:** Hardware-independent contracts defining the operations available to higher-level software.
* **Hardware drivers:** Concrete implementations that interact with the microcontroller peripherals and hardware resources.
* **Functionality modules:** Hardware-independent application services and communication protocols that use the HAL interfaces.

The existing generic wrapper concept shall be replaced by explicit HAL interfaces where interface-based abstraction provides architectural value.

2.1 Architectural layers
~~~~~~~~~~~~~~~~~~~~~~~~

The firmware shall follow the organization below.

RTOS layer
^^^^^^^^^^

Responsible for integrating application functionality with the selected real-time operating system.

Responsibilities include:

* Task creation and management.
* Inter-task communication.
* Queues and semaphores.
* Synchronization and mutual exclusion.
* Scheduling and task execution.
* RTOS-specific resource management.

RTOS-specific dependencies should remain isolated from functionality modules whenever practical.

Functionality layer
^^^^^^^^^^^^^^^^^^^

Responsible for implementing the robot's application-level behavior and reusable software functionality.

Responsibilities include:

* Robot application functionality.
* Motor-control algorithms.
* Communication protocols.
* Message framing and parsing.
* Command interpretation.
* Serialization and deserialization using nanopb.
* Application-level services.

Functionality modules should depend on HAL interfaces rather than directly accessing hardware drivers.

Whenever practical, functionality modules should remain independent of FreeRTOS and other platform-specific implementation details.

Hardware Abstraction Layer (HAL)
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Responsible for defining hardware-independent interfaces through which higher-level software accesses hardware capabilities.

The HAL shall contain two conceptual components.

Interfaces
""""""""""

Define the contracts between functionality modules and hardware implementations.

Examples include:

* SerialPort.
* Motor interface.
* Encoder interface.
* GPIO interface.
* ADC interface.

An interface may use an operations table containing function pointers when runtime implementation substitution is justified.

The interface shall not expose hardware-specific implementation details such as TivaWare types, peripheral registers, or microcontroller-specific configuration structures.

Hardware drivers
""""""""""""""""

Provide concrete implementations of hardware operations.

Responsibilities include:

* Peripheral initialization and configuration.
* Register and peripheral access.
* Hardware-specific data transmission and reception.
* Interrupt and DMA integration.
* Hardware error handling.
* Resource management associated with the peripheral.

Drivers may depend on the microcontroller vendor's hardware libraries, such as TivaWare.

2.2 Serial communication architecture
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Serial communication shall be organized into three distinct components.

SerialPort interface (HAL)
^^^^^^^^^^^^^^^^^^^^^^^^^^

The SerialPort interface shall define a generic byte-stream communication contract.

Its responsibilities include:

* Initialization and deinitialization.
* Reading available bytes.
* Writing byte sequences.
* Reporting operation status and transferred byte counts.
* Dispatching operations to the selected backend implementation.

The interface shall not implement message framing, protocol interpretation, serialization, or formatted logging.

The interface shall remain independent of TivaWare and FreeRTOS.

UART backend (hardware driver)
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

The UART backend shall implement the SerialPort interface using the target microcontroller's UART peripheral.

Its responsibilities include:

* UART peripheral configuration.
* Baud-rate configuration.
* Peripheral-specific transmission and reception.
* Hardware error handling.
* Integration with UART interrupts or DMA when required.

The backend shall implement raw byte-stream operations without adding application-specific delimiters or message framing.

Communication protocol (functionality)
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

The communication protocol module shall operate above the SerialPort interface.

Its responsibilities include:

* Message framing and deframing.
* Frame boundary detection.
* Command identification.
* Message validation.
* Serialization and deserialization.
* Integration with nanopb.
* Handling fragmented and consecutive frames.

The protocol module shall not directly access UART registers or TivaWare functions.

2.3 SerialPort interface-based implementation
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The SerialPort interface may use an operations table to support different hardware implementations.

The interface shall provide operations equivalent to:

* ``initialize``
* ``read``
* ``write``
* ``deinitialize``

An instance shall contain a reference to its operations table and the context required by the selected implementation.

The implementation shall follow the C abstraction conventions defined in the C Abstraction Standard.

The operations table shall be shared when possible, while instance-specific configuration and state shall remain in the corresponding instance context.

The interface implementation shall perform generic argument validation and dispatch operations to the selected backend.

2.4 Dependency direction
~~~~~~~~~~~~~~~~~~~~~~~~

The architecture shall follow this dependency direction:

1. RTOS integration may use functionality modules and RTOS services.
2. Functionality modules may depend on HAL interfaces.
3. Hardware drivers implement HAL interfaces.
4. HAL interfaces shall not depend on concrete hardware drivers.
5. Functionality modules shall not directly depend on TivaWare or peripheral registers.

The intended dependency structure is:

.. code-block:: text

   RTOS Integration
          |
          v
   Functionality
          |
          v
   HAL Interfaces
          |
          v
   Hardware Drivers
          |
          v
   Microcontroller Hardware

This structure establishes a hardware abstraction boundary and supports substitution of concrete implementations without requiring changes to higher-level functionality.

3. Consequences
---------------

3.1 Positive consequences
~~~~~~~~~~~~~~~~~~~~~~~~~

* Clearer separation of hardware-independent interfaces and hardware-specific implementations.
* Reduced coupling between application functionality and peripheral drivers.
* Improved testability through mock implementations.
* Possibility of substituting hardware backends without changing application-level code.
* More consistent use of structures, function pointers, and instance contexts.
* Better separation between communication transport and application protocols.
* Improved portability and maintainability of functionality modules.
* More explicit ownership of hardware and software responsibilities.

3.2 Negative consequences and trade-offs
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

* Additional interface and dispatch code may increase implementation complexity.
* Function-pointer dispatch introduces indirect calls.
* Instance context management requires clear ownership and lifetime rules.
* Existing wrappers and drivers may require refactoring.
* Interface contracts must be maintained consistently across different implementations.
* Concurrency and resource-sharing policies must be explicitly defined for hardware backends.

The use of interfaces and function pointers shall therefore be justified by actual architectural requirements rather than applied indiscriminately to every module.

4. Implementation strategy
--------------------------

The architecture shall be introduced incrementally.

Stage 1 - Define the abstraction conventions
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

* Review and establish the C Abstraction Standard.
* Define naming conventions and interface ownership.
* Define instance context and operations-table conventions.
* Establish initialization, error-handling, and resource-lifecycle policies.

Stage 2 - Refactor serial communication
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

* Introduce the generic SerialPort interface.
* Implement generic dispatch and argument validation.
* Implement the UART backend.
* Remove application-specific framing from the UART driver.
* Introduce a dedicated communication protocol module.
* Adapt the communication task to use the new architecture.

Stage 3 - Verify and document
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

* Unit-test the SerialPort interface.
* Test the UART backend on the TM4C123.
* Unit-test communication framing and parsing independently of the hardware.
* Verify integration with the communication task.
* Document the architecture and implementation.

Stage 4 - Evaluate other firmware modules
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Evaluate existing wrappers and drivers to determine whether they should be refactored to follow the same architectural principles.

Prioritize modules according to coupling, testability, hardware dependencies, and maintainability.

5. Scope and limitations
------------------------

This decision establishes the architectural organization of the firmware and the separation between interfaces, drivers, and functionality modules.

It does not prescribe:

* A specific communication protocol or frame format.
* A specific UART interrupt or DMA implementation.
* A universal requirement to use function pointers in every HAL interface.
* A specific implementation of motor, encoder, GPIO, or ADC interfaces.
* A replacement of FreeRTOS.
* A formal claim of MISRA C compliance.

Detailed implementation conventions shall be maintained in the C Abstraction Standard and in the documentation of the corresponding firmware modules.

6. References
-------------

* Schreiner, A.-T. *Object-Oriented Programming with ANSI-C*.
* Hanson, D. R. *C Interfaces and Implementations*.
* Littlebot Firmware - C Abstraction Standard.
* Littlebot Firmware - OOP Abstraction Audit.