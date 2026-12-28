.. _serial-port-requirements:

Serial Port Interface Requirements
==================================

:Status: Proposed (inherited v0.2 baseline)
:Verification status: Not established by this documentation update

The original SP requirement identifiers and normative text are preserved
verbatim. Allocation identifies the primary responsibility, not a change in
the contract: Interface means generic dispatch and validation; Backend means
a concrete implementation or factory; Shared means both layers; Caller
includes integration responsibilities. Backend-specific derived requirements
are in :ref:`uart-requirements`. No SP identifier is renumbered or duplicated
as a new requirement. See :ref:`serial-port-contract` and
:ref:`serial-port-contract-verification`.

General requirements
--------------------

.. list-table::
   :header-rows: 1
   :widths: 20 65 15

   * - ID
     - Requirement
     - Allocation
   * - SP-GEN-001
     - The interface shall expose initialization, read, write and deinitialization operations.
     - Interface
   * - SP-GEN-002
     - The interface shall transfer raw bytes without inserting, removing or interpreting protocol delimiters or terminators.
     - Shared
   * - SP-GEN-003
     - The generic implementation shall not depend on TivaWare, FreeRTOS or a specific hardware peripheral.
     - Interface
   * - SP-GEN-004
     - The public operations shall dispatch through the bound operations table. All four callbacks shall be non-null before dispatch.
     - Interface
   * - SP-GEN-005
     - Read and write shall not wait for future data or future transmission capacity. Work shall be bounded by the requested transfer size and backend-specific bounded overhead.
     - Shared

Object lifecycle
----------------

.. list-table::
   :header-rows: 1
   :widths: 20 65 15

   * - ID
     - Requirement
     - Allocation
   * - SP-LIFE-001
     - Backend creation shall bind an unbound or bound inactive instance to a valid operations table and context without activating it.
     - Backend
   * - SP-LIFE-002
     - Backend creation shall reject an active instance without changing its binding or state.
     - Backend
   * - SP-LIFE-003
     - Only the generic lifecycle operations shall change the initialized flag after binding.
     - Shared
   * - SP-LIFE-004
     - A successfully deinitialized instance shall retain its binding and support reinitialization.
     - Shared
   * - SP-LIFE-005
     - Read and write shall preserve the instance lifecycle state.
     - Shared
   * - SP-LIFE-006
     - Failed backend initialization shall leave the instance inactive and its resources safe for retry. Failed deinitialization shall leave the instance active with its active-state invariants preserved or restored.
     - Shared
   * - SP-LIFE-007
     - Creation shall permit inactive rebinding without initializing hardware or acquiring active peripheral ownership.
     - Backend
   * - SP-LIFE-008
     - Failed creation shall preserve the previous binding, configuration and lifecycle state.
     - Backend
   * - SP-LIFE-009
     - Successful rebinding shall leave the instance inactive; the previous backend shall have no outstanding operations or ownership requiring release.
     - Backend

Status and validation
---------------------

.. list-table::
   :header-rows: 1
   :widths: 20 65 15

   * - ID
     - Requirement
     - Allocation
   * - SP-ERR-001
     - A null instance or invalid operations table shall return INVALID_ARGUMENT without backend dispatch.
     - Interface
   * - SP-ERR-002
     - Read and write shall reject a null output counter. A valid output counter shall be set to zero before further validation.
     - Interface
   * - SP-ERR-003
     - Validation shall precede dispatch. For transfers, the order shall be output counter, instance, buffer, operations table, lifecycle state, then zero-size handling.
     - Interface
   * - SP-ERR-004
     - Backend status shall be propagated unchanged unless a transfer-count violation is detected.
     - Interface
   * - SP-ERR-005
     - If a backend reports a count greater than the requested size, the generic interface shall return IO and reset the reported count to zero. Transfer progress is then unknown; the caller shall not assume that retrying is safe.
     - Interface
   * - SP-ERR-006
     - On a valid partial transfer followed by an error, the count shall report the successfully transferred prefix. The caller shall evaluate the error before retrying.
     - Shared
   * - SP-ERR-007
     - Public operations and backend callbacks shall conform to their respective status matrices.
     - Shared
   * - SP-ERR-008
     - Init and Deinit shall validate the instance pointer, operations table and lifecycle state in that order before dispatch.
     - Interface
   * - SP-ERR-009
     - Create shall validate pointers, configuration and lifecycle state in that order before modifying the binding or context.
     - Backend
   * - SP-ERR-010
     - Rejected operations shall not dispatch callbacks or modify the binding or lifecycle state; valid transfer counters shall still be zeroed as specified in SP-ERR-002.
     - Interface

Failure and recovery
--------------------

.. list-table::
   :header-rows: 1
   :widths: 20 65 15

   * - ID
     - Requirement
     - Allocation
   * - SP-REC-001
     - Failed creation or rebinding shall preserve the previous binding and state.
     - Backend
   * - SP-REC-002
     - Failed initialization shall leave no outstanding operations or leaked resource ownership.
     - Backend
   * - SP-REC-003
     - Initialization shall be retryable after the failure condition is resolved.
     - Backend
   * - SP-REC-004
     - Transfer failures shall preserve active-state invariants and report valid partial progress under SP-ERR-006.
     - Backend
   * - SP-REC-005
     - Deinit BUSY shall preserve active-state invariants and pending accepted transmission data.
     - Backend
   * - SP-REC-006
     - Deinit IO shall preserve or restore active-state invariants before returning.
     - Backend
   * - SP-REC-007
     - Successful deinitialization shall terminate outstanding operations and release exclusive ownership.
     - Backend
   * - SP-REC-008
     - The generic interface shall not perform hardware-specific recovery.
     - Interface
   * - SP-REC-009
     - Backend callbacks shall not perform application-level retransmission or protocol resynchronization.
     - Backend
   * - SP-REC-010
     - Following a detected count violation, transfer progress shall be treated as unknown and automatic retry shall not be performed.
     - Shared

Initialization
--------------

.. list-table::
   :header-rows: 1
   :widths: 20 65 15

   * - ID
     - Requirement
     - Allocation
   * - SP-INIT-001
     - An already active valid instance shall return ALREADY_INITIALIZED without backend dispatch.
     - Interface
   * - SP-INIT-002
     - A valid inactive instance shall invoke its initialization callback exactly once.
     - Interface
   * - SP-INIT-003
     - Successful initialization shall set initialized to true and return OK.
     - Interface
   * - SP-INIT-004
     - Failed initialization shall preserve initialized as false and propagate the backend status.
     - Interface

Reception
---------

.. list-table::
   :header-rows: 1
   :widths: 20 65 15

   * - ID
     - Requirement
     - Allocation
   * - SP-READ-001
     - A null buffer with nonzero capacity shall return INVALID_ARGUMENT without dispatch.
     - Interface
   * - SP-READ-002
     - A bound inactive instance shall return NOT_INITIALIZED without dispatch.
     - Interface
   * - SP-READ-003
     - Zero capacity on a valid active instance shall return OK and zero bytes without dispatch, including when buffer is NULL.
     - Interface
   * - SP-READ-004
     - No available data shall return OK and zero bytes.
     - Backend
   * - SP-READ-005
     - Partial and complete reads shall return OK and the actual number of bytes received, in stream order.
     - Backend
   * - SP-READ-006
     - The backend shall not write beyond capacity or modify the buffer suffix beyond the successfully received prefix.
     - Backend
   * - SP-READ-007
     - A valid nonzero read shall dispatch exactly once with the supplied buffer and capacity.
     - Interface

Transmission
------------

.. list-table::
   :header-rows: 1
   :widths: 20 65 15

   * - ID
     - Requirement
     - Allocation
   * - SP-WRITE-001
     - A null buffer with nonzero length shall return INVALID_ARGUMENT without dispatch.
     - Interface
   * - SP-WRITE-002
     - A bound inactive instance shall return NOT_INITIALIZED without dispatch.
     - Interface
   * - SP-WRITE-003
     - Zero length on a valid active instance shall return OK and zero bytes without dispatch, including when buffer is NULL.
     - Interface
   * - SP-WRITE-004
     - No available transmission capacity shall return OK and zero bytes.
     - Backend
   * - SP-WRITE-005
     - Partial and complete writes shall report the number of bytes accepted from the beginning of the buffer, preserving stream order.
     - Backend
   * - SP-WRITE-006
     - The backend shall not modify the source buffer or read beyond length.
     - Backend
   * - SP-WRITE-007
     - A valid nonzero write shall dispatch exactly once with the supplied buffer and length.
     - Interface

Deinitialization
----------------

.. list-table::
   :header-rows: 1
   :widths: 20 65 15

   * - ID
     - Requirement
     - Allocation
   * - SP-DEINIT-001
     - A bound inactive instance shall return NOT_INITIALIZED without dispatch.
     - Interface
   * - SP-DEINIT-002
     - A valid active instance shall invoke its deinitialization callback exactly once.
     - Interface
   * - SP-DEINIT-003
     - Pending accepted transmission data shall not be silently discarded. If transmission is pending, deinitialization shall return BUSY without deactivating the instance.
     - Backend
   * - SP-DEINIT-004
     - Successful deinitialization shall set initialized to false and return OK.
     - Interface
   * - SP-DEINIT-005
     - Failed deinitialization shall preserve initialized as true and propagate the backend status.
     - Interface

Memory and ownership
--------------------

.. list-table::
   :header-rows: 1
   :widths: 20 65 15

   * - ID
     - Requirement
     - Allocation
   * - SP-MEM-001
     - Instance and context storage shall be caller-owned and remain valid throughout the binding lifetime.
     - Caller / backend
   * - SP-MEM-002
     - The operations table shall have static lifetime and shall not be modified through the interface.
     - Backend
   * - SP-MEM-003
     - The generic interface and backend shall not dynamically allocate memory.
     - Shared
   * - SP-MEM-004
     - Caller buffers and output counters shall remain valid for the call and shall not overlap each other or instance/context storage. The backend shall not retain caller buffer pointers after returning.
     - Caller / backend
   * - SP-MEM-005
     - Each physical UART peripheral shall have at most one active owner. The caller shall ensure exclusive ownership unless the backend explicitly enforces it.
     - Caller / backend

Concurrency
-----------

.. list-table::
   :header-rows: 1
   :widths: 20 65 15

   * - ID
     - Requirement
     - Allocation
   * - SP-CON-001
     - The caller shall serialize all operations and binding changes on the same instance.
     - Caller
   * - SP-CON-002
     - The generic interface shall not require RTOS synchronization primitives or guarantee ISR safety.
     - Interface
   * - SP-CON-003
     - Backends using interrupts or DMA shall synchronize their internal shared state and preserve the public nonblocking and buffer-lifetime contracts.
     - Backend

Verification
------------

.. list-table::
   :header-rows: 1
   :widths: 20 65 15

   * - ID
     - Requirement
     - Allocation
   * - SP-VER-001
     - Each unit-testable requirement shall be mapped to at least one automated test case.
     - Verification
   * - SP-VER-002
     - Tests shall be independent, repeatable and use freshly initialized fixtures.
     - Verification
   * - SP-VER-003
     - Tests shall assert status, transfer count, state, callback count and buffer effects where applicable.
     - Verification
   * - SP-VER-004
     - Tests shall include nominal, boundary, invalid-argument and backend-failure cases.
     - Verification
   * - SP-VER-005
     - The test suite shall return a nonzero process exit status on failure and produce a test summary.
     - Verification
   * - SP-VER-006
     - Statement and branch coverage of the generic implementation shall be measured. The proposed target is 100 percent of reachable statements and branches, with justified exclusions.
     - Verification
   * - SP-VER-007
     - Host tests should be run with AddressSanitizer and UndefinedBehaviorSanitizer when supported.
     - Verification
   * - SP-VER-008
     - Backend hardware behavior shall be verified separately using target integration tests, including UART loopback.
     - Verification
