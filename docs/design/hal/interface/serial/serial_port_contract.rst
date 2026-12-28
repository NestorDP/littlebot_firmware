.. _serial-port-contract:

Serial Port Interface Contract
==============================

:Status: Proposed
:Version: 0.2 (documentation split)
:Scope: Littlebot firmware hardware abstraction layer
:Verification status: Not yet verified

Purpose
-------

The canonical normative requirements are in :ref:`serial-port-requirements`.
The interface design is in :ref:`serial-port-design`. The concrete TM4C123
UART implementation is specified separately in :ref:`uart-driver-contract`.

This specification defines the observable behavior of the ``SerialPort``
interface independently of its concrete backend. It establishes requirements
for implementation, backend substitution and requirements-based verification.
The term *shall* denotes a mandatory requirement. Requirement identifiers are
stable and shall not be reused for unrelated requirements.

This document defines the intended contract, not a claim that the current
implementation satisfies every requirement or complies with MISRA C.

Architecture and scope
----------------------

The serial interface provides a raw byte stream through an operations table
(``SerialPortOps``) and a backend-specific context. Hardware configuration is
owned by the concrete backend. Message framing, nanopb encoding and decoding,
and command interpretation belong to the communication protocol layer.

Public API
----------

The public header is ``littlebot_hal/interface/serial_port.h`` and the generic
implementation is ``src/littlebot_hal/interface/serial_port.c``. With SerialPortStatus defined as shown in the status section, the operations
and instance layout at the reviewed revision are::

    typedef struct SerialPortClass SerialPort;
    typedef struct {
        SerialPortStatus (*initialize)(SerialPort *self);
        SerialPortStatus (*read)(SerialPort *self, uint8_t *buffer,
                                 size_t capacity, size_t *bytes_read);
        SerialPortStatus (*write)(SerialPort *self, const uint8_t *buffer,
                                  size_t length, size_t *bytes_written);
        SerialPortStatus (*deinitialize)(SerialPort *self);
    } SerialPortOps;

    struct SerialPortClass {
        const SerialPortOps *ops;
        void *context;
        bool initialized;
    };

    SerialPortStatus SerialPort_Init(SerialPort *self);
    SerialPortStatus SerialPort_Read(SerialPort *self, uint8_t *buffer,
                                    size_t capacity, size_t *bytes_read);
    SerialPortStatus SerialPort_Write(SerialPort *self, const uint8_t *buffer,
                                     size_t length, size_t *bytes_written);
    SerialPortStatus SerialPort_Deinit(SerialPort *self);

There is no generic Create operation. A concrete backend factory validates
and binds the caller-owned instance and context. The generic implementation
must not inspect the backend-specific context. All four callbacks must be
non-null even if only one operation is requested.

Object lifecycle
----------------

The caller shall zero-initialize instance storage before its first backend
binding, for example::

    static SerialPort serial_port = {0};

.. list-table:: Valid logical states
   :header-rows: 1

   * - State
     - Operations table
     - initialized
   * - Unbound
     - NULL
     - false
   * - Bound / inactive
     - Valid
     - false
   * - Active
     - Valid
     - true

Backend binding and rebinding
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

A valid binding has four non-null callbacks and a context satisfying the
backend contract. The unbound state has NULL ops and context and a false
initialized flag. An active instance shall always have a valid binding.

.. list-table:: State transition matrix (valid arguments and conforming backend)
   :header-rows: 1

   * - Operation
     - Unbound
     - Inactive
     - Active
   * - Create
     - OK: inactive
     - OK: inactive (rebind)
     - ALREADY_INITIALIZED: active
   * - Init
     - INVALID_ARGUMENT: unbound
     - OK: active; error: inactive
     - ALREADY_INITIALIZED: active
   * - Read / Write
     - INVALID_ARGUMENT: unbound
     - NOT_INITIALIZED: inactive
     - OK or error: active
   * - Deinit
     - INVALID_ARGUMENT: unbound
     - NOT_INITIALIZED: inactive
     - OK: inactive; error: active

Status codes and validation
---------------------------

.. list-table::
   :header-rows: 1
   :widths: 45 55

   * - Status
     - Meaning
   * - ``SERIAL_PORT_OK``
     - Successful operation, including a partial or zero-byte transfer.
   * - ``SERIAL_PORT_ERROR_INVALID_ARGUMENT``
     - Invalid argument or invalid operations table.
   * - ``SERIAL_PORT_ERROR_NOT_INITIALIZED``
     - Operation requires an active instance.
   * - ``SERIAL_PORT_ERROR_ALREADY_INITIALIZED``
     - Initialization or binding attempted on an active instance.
   * - ``SERIAL_PORT_ERROR_IO``
     - Backend I/O failure or detected backend transfer-count contract violation.
   * - ``SERIAL_PORT_ERROR_BUSY``
     - A lifecycle operation cannot complete because a resource is temporarily busy.

The v0.2 source proposed ``SERIAL_PORT_ERROR_BUSY``; the inspected branch already declares it.
Its lifecycle behavior remains a conformance requirement.
Empty receive queues and full transmit queues are normal conditions, not errors.

The count check in SP-ERR-005 detects inconsistent backend reporting; it cannot
undo or prevent an out-of-bounds access already performed by a faulty backend.

Permitted operation statuses
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The following enumeration is the public API baseline::

    typedef enum {
        SERIAL_PORT_OK = 0,
        SERIAL_PORT_ERROR_INVALID_ARGUMENT,
        SERIAL_PORT_ERROR_NOT_INITIALIZED,
        SERIAL_PORT_ERROR_ALREADY_INITIALIZED,
        SERIAL_PORT_ERROR_IO,
        SERIAL_PORT_ERROR_BUSY
    } SerialPortStatus;

.. list-table:: Public operation status matrix
   :header-rows: 1

   * - Status
     - Create
     - Init
     - Read
     - Write
     - Deinit
   * - OK
     - Yes
     - Yes
     - Yes
     - Yes
     - Yes
   * - INVALID_ARGUMENT
     - Yes
     - Yes
     - Yes
     - Yes
     - Yes
   * - NOT_INITIALIZED
     - No
     - No
     - Yes
     - Yes
     - Yes
   * - ALREADY_INITIALIZED
     - Yes
     - Yes
     - No
     - No
     - No
   * - IO
     - No
     - Yes
     - Yes
     - Yes
     - Yes
   * - BUSY
     - No
     - Yes
     - No
     - No
     - Yes

.. list-table:: Backend callback status matrix
   :header-rows: 1

   * - Status
     - initialize
     - read
     - write
     - deinitialize
   * - OK
     - Yes
     - Yes
     - Yes
     - Yes
   * - INVALID_ARGUMENT
     - Yes
     - Yes
     - Yes
     - Yes
   * - NOT_INITIALIZED
     - No
     - No
     - No
     - No
   * - ALREADY_INITIALIZED
     - No
     - No
     - No
     - No
   * - IO
     - Yes
     - Yes
     - Yes
     - Yes
   * - BUSY
     - Yes
     - No
     - No
     - Yes

Yes denotes a permitted outcome; No denotes a contract violation. These
matrices constrain conforming backends; runtime validation of every returned
status is not required. Backend INVALID_ARGUMENT refers to backend-specific
validation. Init BUSY applies when a backend enforces exclusive ownership.

Validation precedence
~~~~~~~~~~~~~~~~~~~~~

Init and Deinit validate instance, complete operations table and lifecycle
in that order. Read and Write first validate the output counter, zero it if
valid, then validate instance, buffer (NULL only for size zero), complete
operations table and lifecycle, in that order. Only after these checks may
zero-size transfers return OK without dispatch. Create validates pointers,
configuration and lifecycle before any mutation. Rejected operations preserve
the object and perform no callback. Backend INVALID_ARGUMENT reports zero
transfer progress. An inactive request, even of size zero, returns
NOT_INITIALIZED after valid earlier checks.

For transfers, SP-ERR-003 applies before dispatch. SP-ERR-005 takes precedence
over backend status propagation after dispatch. IO with a zero count does not
prove that no bytes were transferred.

Backend failure and recovery
----------------------------

The generic interface manages logical state and validation. The backend owns
hardware recovery; the protocol layer owns retransmission and resynchronization.
Failed creation preserves the previous configuration and binding.
Failed Init remains inactive and must leave resources safe for retry,
without outstanding operations or leaked ownership. Transfer errors retain
active invariants and report known prefix progress. Deinit BUSY preserves
active invariants and pending accepted data; Deinit IO preserves or restores
active invariants. Successful Deinit releases exclusive ownership and ends
outstanding operations. Neither layer retries an application transaction;
a count violation makes progress unknown.

A backend unable to preserve these invariants after failure requires a revised
lifecycle contract (for example, an explicit fault state). No such state is
introduced in this version.

Operation requirements
----------------------

Initialization
~~~~~~~~~~~~~~

``SerialPort_Init(self)`` activates a bound inactive instance.
Dispatch exactly once for a valid inactive instance. Set initialized only after callback OK; otherwise propagate
the status and preserve inactivity. Repeated Init returns ALREADY_INITIALIZED.

Reception
~~~~~~~~~

``SerialPort_Read(self, buffer, capacity, bytes_read)`` retrieves available bytes.
A valid nonzero request dispatches once. Empty,
partial and full reads return OK and the actual prefix count. On an error,
report the known successfully received prefix. Preserve order and the buffer
suffix; do not wait for future data or access beyond capacity.

Transmission
~~~~~~~~~~~~

``SerialPort_Write(self, buffer, length, bytes_written)`` accepts bytes for
transmission. Acceptance does not imply physical transmission completion.
A valid nonzero request dispatches once. No available TX capacity is a normal zero-progress OK result. Report the accepted prefix, never modify the
source, and do not wait for future capacity or access beyond length.
Read and Write preserve lifecycle state and propagate backend statuses except
that overreported counts yield IO, zero count and unknown progress.

Deinitialization
~~~~~~~~~~~~~~~~

``SerialPort_Deinit(self)`` deactivates an active instance.
Dispatch exactly once for a valid active instance. On OK set initialized false; on BUSY, IO or INVALID_ARGUMENT retain
the active state and binding. BUSY means accepted data is still pending or
another permitted temporary lifecycle constraint exists; no data is discarded.

Unread receive data may be discarded when deinitialization succeeds. No
requirement is imposed to disable shared peripheral clocks or restore GPIO
configuration, provided resource ownership and safe reinitialization are preserved.

Memory, ownership and concurrency
---------------------------------

The caller owns instance and context storage throughout binding. Operations
tables are immutable and have static lifetime. No heap allocation is allowed.
Buffers and count objects must remain valid for the call and must not overlap
one another or instance/context storage. Neither backend nor interface retains
caller buffers. Serialize all operations on a single instance; coordinate
physical resource exclusivity across instances. There is no RTOS or ISR-safety
guarantee. Interrupt/DMA backends must provide any internal synchronization
needed to meet the same observable contract.

Non-null pointers are not necessarily valid pointers. The caller is responsible
for supplying live, correctly aligned objects and sufficiently sized buffers.
Arbitrary invalid addresses and overlapping storage are outside the supported
contract and shall not be deliberately dereferenced in tests.

Verification and status
-----------------------

The proposed v0.2 behavior is unchanged. See :ref:`serial-port-contract-verification`
for preserved test objectives and acceptance criteria. The backend is verified
independently; passing generic mock tests is not evidence of UART hardware
conformance. No tests or static-analysis runs were performed for this split.
