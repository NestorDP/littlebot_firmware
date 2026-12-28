.. _uart-requirements:

TM4C123 UART Driver Requirements
================================

:Status: Proposed derived requirements
:Verification status: Pending approval and evidence

These new UART identifiers specialize the inherited SP requirements in
:ref:`serial-port-requirements`. They are not replacements for SP IDs. The
complete interface contract applies to the concrete backend. Requirements
specifying proposed ownership enforcement, baud validation, error handling
and recovery are not claims of current functionality. See
:ref:`uart-driver-contract`, :ref:`uart-design` and
:ref:`uart-hardware-configuration`. Verification objectives are specified
in :ref:`uart-verification-plan`.

.. list-table::
   :header-rows: 1
   :widths: 18 47 23 12

   * - ID
     - Requirement
     - Parent requirements
     - Planned tests
   * - UART-ARCH-001
     - The backend shall implement the four SerialPort callbacks through a static const operations table with private TivaWare dependencies and no RTOS dependency.
     - SP-GEN-001, SP-GEN-003, SP-GEN-004, SP-MEM-002, SP-CON-002
     - RV-UART-001
   * - UART-CFG-001
     - The backend shall use UART1 and PB0/PB1 with the UART1 pin mux and only the allocated GPIO resources, as defined in the hardware configuration.
     - SP-MEM-005, SP-REC-002
     - UT-UART-004, IT-UART-001
   * - UART-CFG-002
     - The backend shall configure the nominal 16 MHz PIOSC, 8N1, hardware FIFOs and polling without configured hardware flow control, IRQ or DMA for this baseline.
     - SP-GEN-002, SP-GEN-005, SP-CON-003
     - UT-UART-004, IT-UART-001
   * - UART-CFG-003
     - The backend shall validate baud against an approved range and clock/divisor/error budget before changing the binding or programming hardware; unsupported configurations shall be rejected as INVALID_ARGUMENT.
     - SP-ERR-009, SP-LIFE-008, SP-ERR-007
     - UT-UART-001, IT-UART-002
   * - UART-LIFE-001
     - Create shall validate pointers, configuration and lifecycle in that order; reject an active instance with ALREADY_INITIALIZED after valid inputs and preserve all previous binding, context and configuration on failure.
     - SP-LIFE-001, SP-LIFE-002, SP-LIFE-008, SP-ERR-009, SP-REC-001
     - UT-UART-001
   * - UART-LIFE-002
     - Create shall copy config, bind valid immutable ops and caller-owned context, and leave the instance inactive without hardware access or active ownership; permit inactive rebinding.
     - SP-LIFE-001, SP-LIFE-007, SP-LIFE-009, SP-MEM-001, SP-MEM-002
     - UT-UART-002
   * - UART-OWN-001
     - The backend shall enforce at most one active UART1 owner; an initialization conflict shall return BUSY without disturbing the owner. Claim and release shall be safe under caller serialization across all bindings.
     - SP-MEM-005, SP-ERR-007, SP-REC-002, SP-REC-007, SP-CON-001
     - UT-UART-003, IT-UART-003
   * - UART-INIT-001
     - Initialization shall enable both required peripheral clocks and bound unsuccessful readiness polls to UART_BACKEND_READY_LIMIT per resource; readiness failure shall return IO without unready peripheral accesses.
     - SP-LIFE-006, SP-REC-002, SP-REC-003
     - UT-UART-005
   * - UART-INIT-002
     - Initialization shall configure and enable UART only after ownership and readiness are established; a detectable pending TX condition that would be disrupted shall return BUSY without discarding data.
     - SP-ERR-007, SP-LIFE-006, SP-MEM-005
     - UT-UART-004, UT-UART-006
   * - UART-INIT-003
     - Failed initialization shall release any ownership acquired by that attempt, leave no outstanding operations and permit retry following resolution, without disabling shared clocks or affecting another owner.
     - SP-LIFE-006, SP-REC-002, SP-REC-003
     - UT-UART-005, UT-UART-006, IT-UART-003
   * - UART-READ-001
     - The polling read callback shall transfer only available valid bytes in stream order up to capacity, preserve the suffix and report the known valid prefix; an empty receive path shall return OK and zero.
     - SP-GEN-002, SP-GEN-005, SP-READ-004, SP-READ-005, SP-READ-006, SP-ERR-006
     - UT-UART-007, IT-UART-004
   * - UART-READ-002
     - The backend shall detect supported observable UART receive errors, return IO with the valid prefix already copied, not count a known invalid character, and perform documented safe hardware recovery without protocol retransmission.
     - SP-ERR-006, SP-ERR-007, SP-REC-004, SP-REC-009
     - UT-UART-008, IT-UART-005
   * - UART-WRITE-001
     - The polling write callback shall accept bytes in order up to length without waiting for future capacity; report the accepted prefix, return OK and zero for full TX, preserve the source and report observable I/O errors with known progress.
     - SP-GEN-002, SP-GEN-005, SP-WRITE-004, SP-WRITE-005, SP-WRITE-006, SP-ERR-006
     - UT-UART-009, IT-UART-004
   * - UART-DEINIT-001
     - If accepted TX data is pending in the FIFO or shift register, deinitialization shall return BUSY without disabling UART, releasing ownership or discarding accepted data.
     - SP-DEINIT-003, SP-DEINIT-005, SP-REC-005, SP-ERR-007
     - UT-UART-010, IT-UART-006
   * - UART-DEINIT-002
     - When transmission is complete, successful deinitialization shall disable UART, terminate outstanding operations and release exclusive ownership while retaining binding and configuration for reinitialization.
     - SP-LIFE-004, SP-REC-007, SP-DEINIT-004
     - UT-UART-010, IT-UART-003, IT-UART-006
   * - UART-REC-001
     - Detected transfer errors shall preserve active invariants and valid prefix; deinit IO shall preserve or restore active hardware invariants before returning. No backend callback shall modify initialized or perform protocol retransmission or resynchronization.
     - SP-LIFE-003, SP-LIFE-005, SP-LIFE-006, SP-REC-004, SP-REC-006, SP-REC-009
     - UT-UART-008, UT-UART-011, IT-UART-005
   * - UART-MEM-001
     - The backend shall use caller-owned context and static immutable ops, allocate no heap memory, retain no transfer buffer pointers and respect capacity/length and caller storage preconditions.
     - SP-MEM-001, SP-MEM-002, SP-MEM-003, SP-MEM-004, SP-READ-006, SP-WRITE-006
     - RV-UART-001, UT-UART-007, UT-UART-009
   * - UART-CON-001
     - Integration shall serialize all operations and binding changes sharing UART1, ensure valid non-overlapping contexts, and shall not call the polling backend concurrently from an ISR or task without an approved synchronization strategy.
     - SP-CON-001, SP-CON-002, SP-MEM-001, SP-MEM-005
     - RV-UART-002, IT-UART-003
   * - UART-VER-001
     - Verification shall cover the production backend with deterministic host mocks and target integration tests, including clock/pin configuration, readiness failures, ownership, binary loopback, partial transfers, busy completion and supported RX errors; record evidence and unverified cases.
     - SP-VER-001, SP-VER-002, SP-VER-003, SP-VER-004, SP-VER-005, SP-VER-008
     - RV-UART-003, IT-UART-001, IT-UART-004, IT-UART-005, IT-UART-006

Approval items
--------------

* Approve the exact supported baud domain and line error budget.
* Approve the UART1 ownership enforcement mechanism and cross-instance
  serialization policy; callers remain responsible for integration.
* Verify hardware error observation/clearing and supported failure injection.
* Resolve source alignment findings before acceptance; document any change
  to a proposed requirement or inherited SP contract through review.
