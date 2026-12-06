.. _serial-port-contract:

Serial Port Interface Contract
==============================

:Status: Proposed
:Version: 0.2
:Scope: Littlebot firmware hardware abstraction layer
:Verification status: Not yet verified

Purpose
-------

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

General requirements
--------------------

.. list-table::
   :header-rows: 1
   :widths: 23 77

   * - ID
     - Requirement
   * - SP-GEN-001
     - The interface shall expose initialization, read, write and deinitialization operations.
   * - SP-GEN-002
     - The interface shall transfer raw bytes without inserting, removing or interpreting protocol delimiters or terminators.
   * - SP-GEN-003
     - The generic implementation shall not depend on TivaWare, FreeRTOS or a specific hardware peripheral.
   * - SP-GEN-004
     - The public operations shall dispatch through the bound operations table. All four callbacks shall be non-null before dispatch.
   * - SP-GEN-005
     - Read and write shall not wait for future data or future transmission capacity. Work shall be bounded by the requested transfer size and backend-specific bounded overhead.

Object lifecycle
----------------

The caller shall zero-initialize instance storage before its first backend
binding, for example::

    static SerialPort serial_port = {0};
    static UartTm4c123Context uart_context = {0};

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

.. list-table:: Lifecycle requirements
   :header-rows: 1
   :widths: 23 77

   * - ID
     - Requirement
   * - SP-LIFE-001
     - Backend creation shall bind an unbound or bound inactive instance to a valid operations table and context without activating it.
   * - SP-LIFE-002
     - Backend creation shall reject an active instance without changing its binding or state.
   * - SP-LIFE-003
     - Only the generic lifecycle operations shall change the initialized flag after binding.
   * - SP-LIFE-004
     - A successfully deinitialized instance shall retain its binding and support reinitialization.
   * - SP-LIFE-005
     - Read and write shall preserve the instance lifecycle state.
   * - SP-LIFE-006
     - Failed backend initialization shall leave the instance inactive and its resources safe for retry. Failed deinitialization shall leave the instance active with its active-state invariants preserved or restored.

Backend binding and rebinding
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

A valid binding has four non-null callbacks and a context satisfying the
backend contract. The unbound state has NULL ops and context and a false
initialized flag. An active instance shall always have a valid binding.

.. list-table:: Additional lifecycle requirements
   :header-rows: 1

   * - ID
     - Requirement
   * - SP-LIFE-007
     - Creation shall permit inactive rebinding without initializing hardware or acquiring active peripheral ownership.
   * - SP-LIFE-008
     - Failed creation shall preserve the previous binding, configuration and lifecycle state.
   * - SP-LIFE-009
     - Successful rebinding shall leave the instance inactive; the previous backend shall have no outstanding operations or ownership requiring release.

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

``SERIAL_PORT_ERROR_BUSY`` is a proposed addition to the existing enumeration.
Empty receive queues and full transmit queues are normal conditions, not errors.

.. list-table:: Error requirements
   :header-rows: 1
   :widths: 23 77

   * - ID
     - Requirement
   * - SP-ERR-001
     - A null instance or invalid operations table shall return INVALID_ARGUMENT without backend dispatch.
   * - SP-ERR-002
     - Read and write shall reject a null output counter. A valid output counter shall be set to zero before further validation.
   * - SP-ERR-003
     - Validation shall precede dispatch. For transfers, the order shall be output counter, instance, buffer, operations table, lifecycle state, then zero-size handling.
   * - SP-ERR-004
     - Backend status shall be propagated unchanged unless a transfer-count violation is detected.
   * - SP-ERR-005
     - If a backend reports a count greater than the requested size, the generic interface shall return IO and reset the reported count to zero. Transfer progress is then unknown; the caller shall not assume that retrying is safe.
   * - SP-ERR-006
     - On a valid partial transfer followed by an error, the count shall report the successfully transferred prefix. The caller shall evaluate the error before retrying.

The count check in SP-ERR-005 detects inconsistent backend reporting; it cannot
undo or prevent an out-of-bounds access already performed by a faulty backend.

Permitted operation statuses
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The following enumeration is the proposed public API baseline::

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

.. list-table:: Additional status and validation requirements
   :header-rows: 1

   * - ID
     - Requirement
   * - SP-ERR-007
     - Public operations and backend callbacks shall conform to their respective status matrices.
   * - SP-ERR-008
     - Init and Deinit shall validate the instance pointer, operations table and lifecycle state in that order before dispatch.
   * - SP-ERR-009
     - Create shall validate pointers, configuration and lifecycle state in that order before modifying the binding or context.
   * - SP-ERR-010
     - Rejected operations shall not dispatch callbacks or modify the binding or lifecycle state; valid transfer counters shall still be zeroed as specified in SP-ERR-002.

For transfers, SP-ERR-003 applies before dispatch. SP-ERR-005 takes precedence
over backend status propagation after dispatch. IO with a zero count does not
prove that no bytes were transferred.

Backend failure and recovery
----------------------------

The generic interface manages logical state and validation. The backend owns
hardware recovery; the protocol layer owns retransmission and resynchronization.

.. list-table:: Recovery requirements
   :header-rows: 1

   * - ID
     - Requirement
   * - SP-REC-001
     - Failed creation or rebinding shall preserve the previous binding and state.
   * - SP-REC-002
     - Failed initialization shall leave no outstanding operations or leaked resource ownership.
   * - SP-REC-003
     - Initialization shall be retryable after the failure condition is resolved.
   * - SP-REC-004
     - Transfer failures shall preserve active-state invariants and report valid partial progress under SP-ERR-006.
   * - SP-REC-005
     - Deinit BUSY shall preserve active-state invariants and pending accepted transmission data.
   * - SP-REC-006
     - Deinit IO shall preserve or restore active-state invariants before returning.
   * - SP-REC-007
     - Successful deinitialization shall terminate outstanding operations and release exclusive ownership.
   * - SP-REC-008
     - The generic interface shall not perform hardware-specific recovery.
   * - SP-REC-009
     - Backend callbacks shall not perform application-level retransmission or protocol resynchronization.
   * - SP-REC-010
     - Following a detected count violation, transfer progress shall be treated as unknown and automatic retry shall not be performed.

A backend unable to preserve these invariants after failure requires a revised
lifecycle contract (for example, an explicit fault state). No such state is
introduced in this version.

Operation requirements
----------------------

Initialization
~~~~~~~~~~~~~~

``SerialPort_Init(self)`` activates a bound inactive instance.

.. list-table::
   :header-rows: 1
   :widths: 23 77

   * - ID
     - Requirement
   * - SP-INIT-001
     - An already active valid instance shall return ALREADY_INITIALIZED without backend dispatch.
   * - SP-INIT-002
     - A valid inactive instance shall invoke its initialization callback exactly once.
   * - SP-INIT-003
     - Successful initialization shall set initialized to true and return OK.
   * - SP-INIT-004
     - Failed initialization shall preserve initialized as false and propagate the backend status.

Reception
~~~~~~~~~

``SerialPort_Read(self, buffer, capacity, bytes_read)`` retrieves available bytes.

.. list-table::
   :header-rows: 1
   :widths: 23 77

   * - ID
     - Requirement
   * - SP-READ-001
     - A null buffer with nonzero capacity shall return INVALID_ARGUMENT without dispatch.
   * - SP-READ-002
     - A bound inactive instance shall return NOT_INITIALIZED without dispatch.
   * - SP-READ-003
     - Zero capacity on a valid active instance shall return OK and zero bytes without dispatch, including when buffer is NULL.
   * - SP-READ-004
     - No available data shall return OK and zero bytes.
   * - SP-READ-005
     - Partial and complete reads shall return OK and the actual number of bytes received, in stream order.
   * - SP-READ-006
     - The backend shall not write beyond capacity or modify the buffer suffix beyond the successfully received prefix.
   * - SP-READ-007
     - A valid nonzero read shall dispatch exactly once with the supplied buffer and capacity.

Transmission
~~~~~~~~~~~~

``SerialPort_Write(self, buffer, length, bytes_written)`` accepts bytes for
transmission. Acceptance does not imply physical transmission completion.

.. list-table::
   :header-rows: 1
   :widths: 23 77

   * - ID
     - Requirement
   * - SP-WRITE-001
     - A null buffer with nonzero length shall return INVALID_ARGUMENT without dispatch.
   * - SP-WRITE-002
     - A bound inactive instance shall return NOT_INITIALIZED without dispatch.
   * - SP-WRITE-003
     - Zero length on a valid active instance shall return OK and zero bytes without dispatch, including when buffer is NULL.
   * - SP-WRITE-004
     - No available transmission capacity shall return OK and zero bytes.
   * - SP-WRITE-005
     - Partial and complete writes shall report the number of bytes accepted from the beginning of the buffer, preserving stream order.
   * - SP-WRITE-006
     - The backend shall not modify the source buffer or read beyond length.
   * - SP-WRITE-007
     - A valid nonzero write shall dispatch exactly once with the supplied buffer and length.

Deinitialization
~~~~~~~~~~~~~~~~

``SerialPort_Deinit(self)`` deactivates an active instance.

.. list-table::
   :header-rows: 1
   :widths: 23 77

   * - ID
     - Requirement
   * - SP-DEINIT-001
     - A bound inactive instance shall return NOT_INITIALIZED without dispatch.
   * - SP-DEINIT-002
     - A valid active instance shall invoke its deinitialization callback exactly once.
   * - SP-DEINIT-003
     - Pending accepted transmission data shall not be silently discarded. If transmission is pending, deinitialization shall return BUSY without deactivating the instance.
   * - SP-DEINIT-004
     - Successful deinitialization shall set initialized to false and return OK.
   * - SP-DEINIT-005
     - Failed deinitialization shall preserve initialized as true and propagate the backend status.

Unread receive data may be discarded when deinitialization succeeds. No
requirement is imposed to disable shared peripheral clocks or restore GPIO
configuration, provided resource ownership and safe reinitialization are preserved.

Memory, ownership and concurrency
---------------------------------

.. list-table::
   :header-rows: 1
   :widths: 23 77

   * - ID
     - Requirement
   * - SP-MEM-001
     - Instance and context storage shall be caller-owned and remain valid throughout the binding lifetime.
   * - SP-MEM-002
     - The operations table shall have static lifetime and shall not be modified through the interface.
   * - SP-MEM-003
     - The generic interface and backend shall not dynamically allocate memory.
   * - SP-MEM-004
     - Caller buffers and output counters shall remain valid for the call and shall not overlap each other or instance/context storage. The backend shall not retain caller buffer pointers after returning.
   * - SP-MEM-005
     - Each physical UART peripheral shall have at most one active owner. The caller shall ensure exclusive ownership unless the backend explicitly enforces it.
   * - SP-CON-001
     - The caller shall serialize all operations and binding changes on the same instance.
   * - SP-CON-002
     - The generic interface shall not require RTOS synchronization primitives or guarantee ISR safety.
   * - SP-CON-003
     - Backends using interrupts or DMA shall synchronize their internal shared state and preserve the public nonblocking and buffer-lifetime contracts.

Non-null pointers are not necessarily valid pointers. The caller is responsible
for supplying live, correctly aligned objects and sufficiently sized buffers.
Arbitrary invalid addresses and overlapping storage are outside the supported
contract and shall not be deliberately dereferenced in tests.

Verification specification
--------------------------

Verification strategy
~~~~~~~~~~~~~~~~~~~~~

The generic interface shall be tested on the host independently of the TM4C123.
A deterministic mock backend shall provide configurable return statuses,
transfer counts, receive data, transmit capacity and callback invocation records.
The production generic source shall be compiled into the test executable without
modifying its implementation for individual test cases.

.. list-table:: Verification requirements
   :header-rows: 1
   :widths: 23 77

   * - ID
     - Requirement
   * - SP-VER-001
     - Each unit-testable requirement shall be mapped to at least one automated test case.
   * - SP-VER-002
     - Tests shall be independent, repeatable and use freshly initialized fixtures.
   * - SP-VER-003
     - Tests shall assert status, transfer count, state, callback count and buffer effects where applicable.
   * - SP-VER-004
     - Tests shall include nominal, boundary, invalid-argument and backend-failure cases.
   * - SP-VER-005
     - The test suite shall return a nonzero process exit status on failure and produce a test summary.
   * - SP-VER-006
     - Statement and branch coverage of the generic implementation shall be measured. The proposed target is 100 percent of reachable statements and branches, with justified exclusions.
   * - SP-VER-007
     - Host tests should be run with AddressSanitizer and UndefinedBehaviorSanitizer when supported.
   * - SP-VER-008
     - Backend hardware behavior shall be verified separately using target integration tests, including UART loopback.

Mock backend requirements
~~~~~~~~~~~~~~~~~~~~~~~~~

The mock shall record callback counts, received arguments and transmitted bytes.
It shall support empty, partial and complete transfers, injected errors and busy
responses. For overreported-count tests, it shall report an excessive count
without actually accessing memory outside the supplied buffer.

Unit test specification and traceability
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

All test cases below are planned, not executed. Parameterized cases may be
implemented as multiple test functions. Unless stated otherwise, transfer tests
use a valid active instance and initialized output counters with sentinel values.

.. list-table:: Generic interface unit tests
   :header-rows: 1
   :widths: 17 25 58

   * - Test ID
     - Requirements
     - Stimulus and expected result
   * - UT-SP-001
     - SP-ERR-001
     - Call each public operation with NULL self; expect INVALID_ARGUMENT, no dispatch, and zero valid transfer counters.
   * - UT-SP-002
     - SP-GEN-004, SP-ERR-001
     - Test NULL ops and each missing callback separately for every public operation; expect INVALID_ARGUMENT and no dispatch.
   * - UT-SP-003
     - SP-INIT-001
     - Initialize an active instance; expect ALREADY_INITIALIZED and no callback.
   * - UT-SP-004
     - SP-INIT-002, SP-INIT-003, SP-LIFE-003
     - Initialize a bound inactive instance with mock OK; expect one callback and active state.
   * - UT-SP-005
     - SP-INIT-004, SP-ERR-004
     - Inject initialization failure; expect propagated error and inactive state.
   * - UT-SP-006
     - SP-ERR-002
     - Pass NULL output counter to read and write; expect INVALID_ARGUMENT and no dispatch.
   * - UT-SP-007
     - SP-READ-001, SP-WRITE-001, SP-ERR-002
     - Pass NULL buffer with nonzero size; expect INVALID_ARGUMENT, zero count and no dispatch.
   * - UT-SP-008
     - SP-READ-002, SP-WRITE-002
     - Read and write a bound inactive instance; expect NOT_INITIALIZED, zero count and no dispatch.
   * - UT-SP-009
     - SP-READ-003, SP-WRITE-003
     - Request zero bytes with NULL and non-null buffers; expect OK, zero count and no dispatch.
   * - UT-SP-010
     - SP-READ-004, SP-LIFE-005
     - Read from an empty mock; expect OK, zero count, unchanged buffer and active state.
   * - UT-SP-011
     - SP-READ-005, SP-READ-006, SP-READ-007, SP-GEN-002
     - Request 8 bytes with 3 available, including zero and delimiter bytes; expect exact prefix, count 3, unchanged suffix and one callback.
   * - UT-SP-012
     - SP-READ-005, SP-READ-006
     - Read exactly the requested capacity; expect exact data and intact guard bytes around the destination.
   * - UT-SP-013
     - SP-WRITE-004, SP-LIFE-005
     - Write with zero mock TX capacity; expect OK, zero accepted bytes and active state.
   * - UT-SP-014
     - SP-WRITE-005, SP-WRITE-006, SP-WRITE-007, SP-GEN-002
     - Write 8 bytes with capacity 3; expect exact accepted prefix, count 3, unchanged source and one callback.
   * - UT-SP-015
     - SP-WRITE-005, SP-WRITE-006
     - Write with sufficient capacity; expect all bytes accepted in order and unchanged source.
   * - UT-SP-016
     - SP-ERR-004, SP-ERR-006, SP-LIFE-005
     - Inject read/write IO errors with zero and nonzero valid counts; expect propagated status, exact count and unchanged active state.
   * - UT-SP-017
     - SP-ERR-005
     - Mock reports requested size plus one without unsafe access; expect IO and zero count for read and write.
   * - UT-SP-018
     - SP-DEINIT-001
     - Deinitialize a bound inactive instance; expect NOT_INITIALIZED and no callback.
   * - UT-SP-019
     - SP-DEINIT-002, SP-DEINIT-004, SP-LIFE-003
     - Deinitialize an active instance with mock OK; expect one callback and inactive state.
   * - UT-SP-020
     - SP-DEINIT-005, SP-ERR-004
     - Inject deinitialization BUSY and IO; expect propagated status and active state.
   * - UT-SP-021
     - SP-LIFE-004
     - Initialize, deinitialize and initialize again; expect success and unchanged ops/context binding.
   * - UT-SP-022
     - SP-ERR-003
     - Combine invalid arguments and inactive state; verify validation precedence, including inactive zero-size requests.
   * - UT-SP-023
     - SP-GEN-004, SP-LIFE-005
     - Bind two independent mock contexts; verify operations dispatch to the correct instance without cross-instance state changes.
   * - UT-SP-024
     - SP-READ-005, SP-WRITE-005
     - Exercise successive partial transfers using the remaining buffer suffix; verify reconstructed byte stream has no duplicates or omissions.

State transition unit tests
~~~~~~~~~~~~~~~~~~~~~~~~~~~

Use a fresh fixture for each test sequence. A mock binding helper establishes
unbound or inactive fixtures; concrete Create behavior is tested separately.
Assert status, state, binding identity and callback count after each step.
All cases are planned, not executed.

.. list-table:: Additional generic unit tests
   :header-rows: 1

   * - Test ID
     - Requirements
     - Sequence and expected result
   * - UT-SP-025
     - SP-REC-003, SP-INIT-004, SP-ERR-007
     - Inactive: inject Init IO, BUSY and INVALID_ARGUMENT separately; remain inactive, then inject OK and become active.
   * - UT-SP-026
     - SP-REC-005, SP-DEINIT-005
     - Active: Deinit BUSY, remain active; Deinit OK, become inactive; Init OK, become active.
   * - UT-SP-027
     - SP-ERR-001, SP-ERR-010
     - Unbound: invoke Init, Read, Write and Deinit with otherwise valid arguments; each returns INVALID_ARGUMENT without dispatch; transfer counts are zero.
   * - UT-SP-028
     - SP-LIFE-003, SP-LIFE-004, SP-LIFE-005, SP-INIT-001, SP-DEINIT-001
     - Inactive: Init OK, repeated Init ALREADY_INITIALIZED, Read OK, Write OK, Deinit OK, repeated Deinit NOT_INITIALIZED, Init OK. Assert each state and callback delta.
   * - UT-SP-029
     - SP-ERR-003, SP-ERR-008, SP-ERR-010
     - Exercise invalid ops with active and inactive flags, null counters, null buffers with nonzero size, inactive zero-size transfers and active zero-size transfers; verify precedence and no dispatch.
   * - UT-SP-030
     - SP-ERR-004, SP-ERR-007, SP-LIFE-005
     - Parameterize Read and Write with all permitted callback statuses (OK, INVALID_ARGUMENT, IO), valid counts and applicable buffer effects; remain active. INVALID_ARGUMENT reports zero progress.
   * - UT-SP-031
     - SP-ERR-005, SP-REC-010
     - Inject excessive counts with OK and IO for both transfers; expect IO and zero count, unchanged logical state; no automatic retry by the interface.
   * - UT-SP-032
     - SP-ERR-007, SP-DEINIT-005, SP-REC-006
     - Active: inject Deinit INVALID_ARGUMENT and IO separately; preserve active flag and binding; subsequent mock OK transitions to inactive.

State coverage shall include all three valid states. State-operation coverage
shall include every cell in the state transition matrix, using concrete backend
tests for Create. Exercise every permitted status and verify invalid transitions
and multi-operation sequences. Generic tests establish logical state only;
physical recovery requires backend verification.

Additional verification and acceptance
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Not every requirement can be established by generic mock tests. The following
verification activities complement the unit test suite.

.. list-table::
   :header-rows: 1
   :widths: 20 34 46

   * - ID
     - Requirements
     - Verification activity
   * - RV-SP-001
     - SP-GEN-003, SP-MEM-002, SP-MEM-003, SP-CON-002
     - Review dependencies, storage declarations and allocation/synchronization calls; compile generic source on host without target libraries.
   * - RV-SP-002
     - SP-MEM-001, SP-MEM-004, SP-MEM-005, SP-CON-001
     - Review caller lifetime, ownership and serialization rules and their usage in integration code.
   * - IT-SP-001
     - SP-LIFE-001, SP-LIFE-002
     - Test concrete backend binding and active-instance recreation rejection, using a driver stub or target hardware.
   * - IT-SP-002
     - SP-LIFE-006
     - Inject backend initialization and deinitialization failures; verify safe resource state and retry behavior.
   * - IT-SP-003
     - SP-GEN-002, SP-READ-004 through SP-READ-006, SP-WRITE-004 through SP-WRITE-006
     - Verify UART loopback with binary data, partial transfers and FIFO boundary conditions.
   * - IT-SP-004
     - SP-DEINIT-003
     - Request deinitialization during transmission; verify BUSY, no discarded accepted data and successful retry after completion.
   * - IT-SP-005
     - SP-GEN-005, SP-MEM-004, SP-CON-003
     - Review and measure bounded transfer behavior; verify caller buffer lifetime and internal synchronization for each applicable backend.
   * - IT-SP-006
     - SP-ERR-004, SP-ERR-006
     - Inject supported UART receive/transmit error conditions and verify backend error and partial-progress semantics.

.. list-table:: Additional backend verification
   :header-rows: 1

   * - ID
     - Requirements
     - Verification activity
   * - IT-SP-007
     - SP-LIFE-007 through SP-LIFE-009, SP-ERR-009, SP-REC-001
     - Test unbound creation, inactive rebinding, active rejection, invalid configuration precedence and failed rebinding preservation; initialize and dispatch through the new binding.
   * - IT-SP-008
     - SP-REC-002 through SP-REC-006
     - Inject applicable initialization, transfer and deinitialization failures; verify actual resource invariants and retry after recovery.
   * - IT-SP-009
     - SP-REC-007
     - Verify successful deinitialization releases exclusive ownership and leaves no outstanding operations.
   * - RV-SP-003
     - SP-ERR-007, SP-REC-008 through SP-REC-010
     - Review callback status restrictions, recovery boundaries and caller handling of unknown progress.

Completion criteria:

* The contract is reviewed and approved.
* Generic and backend implementations are reconciled with the requirements.
* All planned generic unit tests pass and coverage results are recorded.
* Configured static analysis reports no unexplained application diagnostics.
* Target integration tests pass before declaring the UART backend verified.
* Deferred diagnostics, unmet requirements and justified coverage exclusions are documented.

Implementation alignment notes
------------------------------

Version 0.2 proposes inactive rebinding, strict initialization, the status
matrices, validation precedence and recovery guarantees for developer approval.

The proposed contract introduces requirements that may not yet be satisfied by
the current polling backend: BUSY status, active-instance recreation rejection,
resource recovery after initialization failure, receive error reporting and
explicit peripheral ownership. These shall be reviewed before implementation
acceptance. External Clang-Tidy diagnostics remain a deferred investigation.

The unit testing framework is intentionally unspecified. The test IDs can be
implemented with Unity, CMocka, GoogleTest or another suitable host framework.
The API documentation in ``serial_port.h`` should reference the applicable
requirement identifiers and remain consistent with this specification.
