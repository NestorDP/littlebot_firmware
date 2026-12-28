.. _uart-design:

TM4C123 TivaWare UART Driver Design
===================================

:Status: Source-reviewed design and proposed conformance changes
:Source baseline: refactoring_oop_emulation, 9fcc2ad5d51c2c351d759af322fd2e4546dfb90a

Architecture
------------

The backend adapts the generic interface to UART1 through TivaWare. Its
source owns the immutable operations table and private Uart_Initialize,
Uart_Read, Uart_Write and Uart_Deinitialize callbacks. See
:ref:`serial-port-design`, :ref:`uart-driver-contract`,
:ref:`uart-requirements` and :ref:`uart-hardware-configuration`.
The related existing backend architecture decision is ADR-007.

.. code-block:: text

    SerialPort interface
             |
             | SerialPortOps
             v
     uart_tm4c123_tivaware.c
       |                 |
       v                 v
    context      TivaWare SysCtl, GPIO, UART
    baud_rate             |
                          v
                      UART1 / PB0-PB1

.. list-table::
   :header-rows: 1

   * - File
     - Responsibility
   * - ``include/littlebot_hal/hardware_driver/uart_tm4c123_tivaware.h``
     - Backend config, context and factory API.
   * - ``src/littlebot_hal/hardware_driver/uart_tm4c123_tivaware.c``
     - Fixed allocation, static ops, callbacks and TivaWare accesses.
   * - ``include/littlebot_hal/interface/serial_port.h``
     - Shared interface types and functions.

Object composition
------------------

Example using current types (115200 illustrative, subject to approval).
The application checks every return status before proceeding.

.. code-block:: c

   static SerialPort serial_port = {0};
   static UartTm4c123Context uart_context = {0};
   static const UartTm4c123Config uart_config = {
       .baud_rate = 115200U
   };

   /* In the composition root: */
   SerialPortStatus status =
       UartTm4c123_Create(&serial_port, &uart_context, &uart_config);
   if (status == SERIAL_PORT_OK) {
       status = SerialPort_Init(&serial_port);
   }
   /* Check status before using the interface. */

Subsequent calls use the SerialPort API. On Deinit BUSY defer retry until
TX completion; do not spin indefinitely within the driver.

Initialization and ownership
----------------------------

Current sequence: enable GPIOB and UART1 clocks; bound readiness checks;
disable UART; configure PB0/PB1 mux and UART pin type; select PIOSC;
configure baud/8N1; enable FIFO; enable UART. Context or readiness
failure produces an error. Create binds and copies baud without hardware
initialization.

Proposed conformance sequence (not implemented here):

#. Validate context and approved config.
#. Under caller serialization, reject an already owned UART1 and claim
   ownership. A private owner pointer is proposed because the hardware
   allocation is fixed; an equivalent mechanism is acceptable.
#. Enable required clocks and bound each ready wait; do not access unready
   peripheral registers.
#. If detectable pending TX would be disrupted, return BUSY and unwind
   the attempt safely rather than disabling the UART.
#. Configure and enable UART with the approved settings.
#. Return OK, retain ownership; generic layer sets initialized.
#. On failure release ownership acquired by this attempt and undo only
   safe actions; preserve other resource users.

No owner pointer may outlive its live instance. The caller serializes across
bindings; no unsafe clock disabling or owner release is assumed.

Polling transfer design
-----------------------

Read invokes UARTCharGetNonBlocking until capacity or negative (empty)
result. Write invokes UARTCharPutNonBlocking until length or a false
result. Counts correspond to the accepted/received prefix, with no waiting
for future progress. In an error-aware revision, capture available RX error
information without double consumption, stop at the first detected failure,
preserve the valid prefix and clear/recover according to device/SDK rules.
This behavior requires implementation and verification.

Deinitialization
----------------

Check UARTBusy (FIFO and shift-register activity). If busy, return BUSY
without UARTDisable, owner release or lifecycle changes. Otherwise disable
UART and release owner; return OK and let the generic layer clear initialized.
Maintain binding/config for reinit. The current implementation returns IO
on busy instead of BUSY.

Implementation alignment findings
---------------------------------

.. list-table::
   :header-rows: 1
   :widths: 25 40 35

   * - Area
     - Source-reviewed implementation
     - Proposed action / status
   * - Factory validation
     - Checks NULL and zero baud; overwrites binding/flag even if active.
     - Reject active recreation and unsupported baud before mutation. UART-CFG-003, UART-LIFE-001 (open).
   * - Ownership
     - Fixed UART1, no explicit active owner record.
     - Exclusive initialization, safe release and competing bindings. UART-OWN-001 (open).
   * - Readiness and rollback
     - Bounded polls, IO on timeout; no explicit ownership or rollback.
     - Verify safe retry/unwind and shared clocks. UART-INIT-001, UART-INIT-003 (open).
   * - Deinit busy
     - UARTBusy prevents disable, returns IO.
     - Return BUSY and preserve pending data. UART-DEINIT-001 (open).
   * - RX errors
     - Casts nonnegative return to uint8_t; no explicit error observation.
     - Define and test error observation, clearing, prefix. UART-READ-002 (open).
   * - TX
     - Polling nonblocking acceptance.
     - Verify bounded work, prefix and source invariants. UART-WRITE-001 (verification pending).
   * - Hardware
     - UART1/PB0/PB1, PIOSC, 8N1, FIFO.
     - Verify electrical wiring, baud and service timing. UART-CFG-001 through UART-CFG-003 (target pending).

The original v0.2 proposed inactive rebinding, strict initialization,
status matrices, validation precedence and recovery guarantees. This
documentation does not approve the proposals, modify code or close any
finding. External Clang-Tidy diagnostics remain deferred. Review resource
ownership with the project's GPIO abstraction and future DMA strategy.

Verification
------------

Use TivaWare mocks for call order, status injection, ownership, partial
counts and absence of illegal calls. Independently verify generic
dispatch. Target tests establish wiring, line timing, binary loopback,
FIFO behavior, real TX completion and supported RX errors; mock readiness
does not prove physical timing. See :ref:`uart-verification-plan`.
