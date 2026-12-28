.. _serial-port-design:

Serial Port Interface Design
============================

:Status: Proposed v0.2 documentation split
:Layer: HAL / interface
:Source baseline: refactoring_oop_emulation, 9fcc2ad5d51c2c351d759af322fd2e4546dfb90a

Purpose and architecture
------------------------

The interface decouples raw-byte clients from hardware. Its behavior is defined
by :ref:`serial-port-contract` and :ref:`serial-port-requirements`.

.. code-block:: text

    Communication protocol / transport client
                         |
                         v
            SerialPort public interface
            (validation and lifecycle)
                         |
                         v
           SerialPortOps + opaque context
                         |
                         v
             Concrete UART or host mock
                         |
                         v
               Peripheral / hardware library

Message framing, nanopb, command interpretation and retransmission are
protocol responsibilities. Clock, GPIO, baud, FIFO, DMA and interrupt
configuration belong to the concrete backend. No interface hardware
configuration document is needed because this component is platform independent.

File organization
-----------------

.. list-table::
   :header-rows: 1

   * - File
     - Responsibility
   * - ``include/littlebot_hal/interface/serial_port.h``
     - Public types, status codes, operations table and functions.
   * - ``src/littlebot_hal/interface/serial_port.c``
     - Validation, dispatch, count checking and lifecycle transitions.
   * - Concrete backend header/source
     - Context, configuration, binding factory and callbacks.
   * - Host mock
     - Deterministic independent callback implementation for interface tests.

The backend includes the interface, never the reverse. The generic
implementation uses standard C types and does not depend on TivaWare or
FreeRTOS. This supports the project's C object-oriented emulation pattern.

Object lifecycle
----------------

Caller-owned SerialPort holds an immutable static operations table, opaque
context and initialized flag. The generic code does not interpret context.
Create binds without activation; generic lifecycle calls alone change the
flag after binding.

.. code-block:: text

    UNBOUND -- Create OK --> INACTIVE -- Init OK --> ACTIVE
                                ^                      |
                                +----- Deinit OK ------+

Failure preserves state; inactive rebinding is permitted and active rebinding
is rejected. See the interface contract for the complete state/status matrices.

Operation flow
--------------

Lifecycle calls validate instance, ops and state, invoke one callback, and
update the flag only after success. Transfers validate and zero the output
counter before further checks. Valid active zero-size calls skip dispatch.
Nonzero transfers delegate once, then validate reported count. Overreporting
produces IO and unknown progress; automatic retry is prohibited. Otherwise
return the backend status and valid prefix count. Recovery belongs to the
backend. TX acceptance does not mean physical completion.

No internal waiting, allocation, queueing or RTOS synchronization is added
at this layer. The caller serializes operations, maintains object/buffer
lifetimes and coordinates resource ownership across concrete instances.
Clients call the public interface, not callbacks; the composition root
selects the backend and allocates its context.

Implementation alignment
------------------------

Source review found that the generic implementation already validates all
four callbacks, implements the prescribed precedence, bypasses dispatch for
active zero-size requests, detects excessive counts and updates lifecycle
flags only after callback success. This is not a conformance test.

The enum already includes BUSY. Update Init/Deinit Doxygen return lists to
include BUSY and describe Write counts as accepted bytes rather than
physically transmitted bytes. The v0.2 lifecycle and recovery proposals
remain subject to approval; generic code does not enforce physical ownership.

Verification
------------

See :ref:`serial-port-contract-verification`. Compile the production generic
source on the host with a deterministic mock. Record state/status coverage,
coverage exclusions, sanitizer and static-analysis results. Unity, CMocka,
GoogleTest or another framework may be selected; no framework is mandated.
External Clang-Tidy diagnostics remain deferred. No test execution or MISRA
C compliance is claimed by this documentation.
