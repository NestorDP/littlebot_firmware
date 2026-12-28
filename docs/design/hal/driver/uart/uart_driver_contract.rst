.. _uart-driver-contract:

TM4C123 TivaWare UART Driver Contract
=====================================

:Status: Proposed backend specialization of Serial Port v0.2
:Layer: HAL / hardware driver
:Verification status: Not established by this update

Scope
-----

This driver implements :ref:`serial-port-contract` using the fixed UART1
allocation in :ref:`uart-hardware-configuration`. It owns configuration,
hardware validation, peripheral ownership and error mapping/recovery.
It does not implement framing, application protocol or RTOS scheduling.
Derived requirements: :ref:`uart-requirements`. Design: :ref:`uart-design`.

Backend public API
------------------

The reviewed header is
``include/littlebot_hal/hardware_driver/uart_tm4c123_tivaware.h``::

    typedef struct {
        uint32_t baud_rate;
    } UartTm4c123Config;

    typedef struct {
        UartTm4c123Config config;
    } UartTm4c123Context;

    SerialPortStatus UartTm4c123_Create(
        SerialPort *serial_port,
        UartTm4c123Context *context,
        const UartTm4c123Config *config);

The header exposes no TivaWare types. After Create, clients use SerialPort_Init,
SerialPort_Read, SerialPort_Write and SerialPort_Deinit. Backend callbacks
and the ops table are private.

Binding and ownership
---------------------

Instance and context are caller-owned, valid and non-overlapping; zero the
instance before first binding. A context cannot be shared between live
bindings. Copy config by value; the config object need not outlive Create.
Validate pointers, supported baud configuration and lifecycle, in that order,
before mutation.

.. list-table::
   :header-rows: 1

   * - Condition
     - Result
   * - Invalid pointer or unsupported baud
     - INVALID_ARGUMENT; preserve binding and configuration
   * - Valid inputs, active instance
     - ALREADY_INITIALIZED; preserve binding and configuration
   * - Valid inputs, unbound or inactive
     - OK; install ops/context, copy config and leave inactive

Create performs no hardware accesses or active ownership acquisition.
Different inactive bindings may target UART1, but at most one can be active.
This specialization proposes enforcing exclusive ownership at Init and
returning BUSY on conflict, in addition to caller serialization. The
current backend does not enforce it; SP-MEM-005 allows caller enforcement in
the generic contract.

Callback semantics
------------------

Callbacks use the inherited callback status matrix. NOT_INITIALIZED and
ALREADY_INITIALIZED are public lifecycle outcomes, not callback outcomes.
Backend-specific INVALID_ARGUMENT reports zero transfer progress.
Callbacks do not modify initialized.

.. list-table::
   :header-rows: 1
   :widths: 20 36 44

   * - Callback
     - Successful behavior
     - Failure / boundary behavior
   * - Uart_Initialize
     - Claim ownership, enable clocks, bound ready checks, configure and enable UART.
     - INVALID_ARGUMENT for invalid context/config; BUSY for ownership or pending TX conflict; IO for readiness/hardware failure. No leaked ownership or outstanding operations.
   * - Uart_Read
     - Consume valid available RX bytes in order up to capacity, report exact prefix.
     - Empty is OK, zero; detected receive error is IO with known valid prefix. Preserve suffix; no waiting.
   * - Uart_Write
     - Accept ordered bytes until length or no capacity; report exact accepted prefix.
     - Full is OK, zero; detected I/O failure is IO with known prefix. No waiting or source modification.
   * - Uart_Deinitialize
     - When transmission is complete, disable UART and release ownership; retain config/binding.
     - BUSY if accepted data is pending (FIFO or shift register); preserve enabled hardware, data and ownership. IO requires preserving or restoring active invariants.

Proposed RX error policy: stop at a detected framing, parity, break or overrun
error; report IO and valid prefix already copied. A known invalid character
is not counted. Overrun may mean data loss; do not promise reconstruction.
Establish the exact driverlib status observation and clearing sequence
before implementation; never consume an extra byte merely to check errors.
Do not invent an unobservable TX error mechanism. Protocol recovery remains
above the interface.

Recovery and concurrency
------------------------

On readiness failure, do not access unready peripheral registers. Unwind
attempted ownership and safe resources without affecting shared clocks or
another owner. Preserve safe retry. Deinit BUSY must not discard accepted
TX data. A failure incompatible with active invariants requires revising
the lifecycle contract; no implicit fault state is added.

Successful Deinit may discard unread RX data. Clock disabling or GPIO mux
restoration is not mandated provided ownership and reinitialization are
safe. Serialize operations including across bindings sharing UART1.
No heap allocation, retained caller buffers, IRQ/DMA or ISR-safety guarantee
in the polling baseline.

Verification and conformance
----------------------------

See :ref:`uart-verification-plan`. Active recreation rejection, BUSY return on
deinit, approved baud domain, receive error detection and explicit ownership
and recovery are open alignment items (see :ref:`uart-design`). No production
source was changed and no conformance test was executed in this update.
