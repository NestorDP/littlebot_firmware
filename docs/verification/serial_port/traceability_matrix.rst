Serial Port Verification Traceability Matrix
============================================

Baseline: serial_port_contract_v0.2.rst.
Evidence: supplied make coverage console log (73 tests passed, including 51 interface tests).
The log does not identify a Git revision. Coverage metrics and sanitizer results are not attached.
All adequacy decisions remain pending source review. Integration and review results are not established.

Verification objectives
-----------------------

.. list-table:: Objective-to-procedure mapping
   :header-rows: 1

   * - Objective
     - Contract requirements
     - Expected scenario
     - Candidate procedures
     - Execution / adequacy
   * - UT-SP-001
     - SP-ERR-001
     - Call each public operation with NULL self; expect INVALID_ARGUMENT, no dispatch, and zero valid transfer counters.
     - ``deinit::Test_UT_SP_001_DeinitNullInstance``; ``init::Test_UT_SP_001_NullInstance``; ``read::Test_UT_SP_001_ReadNullInstance``; ``write::Test_UT_SP_001_WriteNullInstance``
     - PASS in supplied log / review pending
   * - UT-SP-002
     - SP-GEN-004, SP-ERR-001
     - Test NULL ops and each missing callback separately for every public operation; expect INVALID_ARGUMENT and no dispatch.
     - ``deinit::Test_UT_SP_002_NullOperations``; ``deinit::Test_UT_SP_002_MissingCallbacks``; ``init::Test_UT_SP_002_NullOperations``; ``init::Test_UT_SP_002_MissingCallbacks``; ``read::Test_UT_SP_002_InvalidOperations``; ``write::Test_UT_SP_002_InvalidOperations``
     - PASS in supplied log / review pending
   * - UT-SP-003
     - SP-INIT-001
     - Initialize an active instance; expect ALREADY_INITIALIZED and no callback.
     - ``init::Test_UT_SP_003_AlreadyInitialized``
     - PASS in supplied log / review pending
   * - UT-SP-004
     - SP-INIT-002, SP-INIT-003, SP-LIFE-003
     - Initialize a bound inactive instance with mock OK; expect one callback and active state.
     - ``init::Test_UT_SP_004_InitializeSuccess``
     - PASS in supplied log / review pending
   * - UT-SP-005
     - SP-INIT-004, SP-ERR-004
     - Inject initialization failure; expect propagated error and inactive state.
     - ``init::Test_UT_SP_005_InitializeFailure``
     - PASS in supplied log / review pending
   * - UT-SP-006
     - SP-ERR-002
     - Pass NULL output counter to read and write; expect INVALID_ARGUMENT and no dispatch.
     - ``read::Test_UT_SP_006_NullOutputCount``; ``write::Test_UT_SP_006_NullOutputCount``
     - PASS in supplied log / review pending
   * - UT-SP-007
     - SP-READ-001, SP-WRITE-001, SP-ERR-002
     - Pass NULL buffer with nonzero size; expect INVALID_ARGUMENT, zero count and no dispatch.
     - ``read::Test_UT_SP_007_NullBuffer``; ``write::Test_UT_SP_007_NullBuffer``
     - PASS in supplied log / review pending
   * - UT-SP-008
     - SP-READ-002, SP-WRITE-002
     - Read and write a bound inactive instance; expect NOT_INITIALIZED, zero count and no dispatch.
     - ``read::Test_UT_SP_008_NotInitialized``; ``write::Test_UT_SP_008_NotInitialized``
     - PASS in supplied log / review pending
   * - UT-SP-009
     - SP-READ-003, SP-WRITE-003
     - Request zero bytes with NULL and non-null buffers; expect OK, zero count and no dispatch.
     - ``read::Test_UT_SP_009_ZeroCapacity``; ``write::Test_UT_SP_009_ZeroLength``
     - PASS in supplied log / review pending
   * - UT-SP-010
     - SP-READ-004, SP-LIFE-005
     - Read from an empty mock; expect OK, zero count, unchanged buffer and active state.
     - ``read::Test_UT_SP_010_EmptyRead``
     - PASS in supplied log / review pending
   * - UT-SP-011
     - SP-READ-005, SP-READ-006, SP-READ-007, SP-GEN-002
     - Request 8 bytes with 3 available, including zero and delimiter bytes; expect exact prefix, count 3, unchanged suffix and one callback.
     - ``read::Test_UT_SP_011_PartialRead``
     - PASS in supplied log / review pending
   * - UT-SP-012
     - SP-READ-005, SP-READ-006
     - Read exactly the requested capacity; expect exact data and intact guard bytes around the destination.
     - ``read::Test_UT_SP_012_CompleteRead``
     - PASS in supplied log / review pending
   * - UT-SP-013
     - SP-WRITE-004, SP-LIFE-005
     - Write with zero mock TX capacity; expect OK, zero accepted bytes and active state.
     - ``write::Test_UT_SP_013_FullTxBuffer``
     - PASS in supplied log / review pending
   * - UT-SP-014
     - SP-WRITE-005, SP-WRITE-006, SP-WRITE-007, SP-GEN-002
     - Write 8 bytes with capacity 3; expect exact accepted prefix, count 3, unchanged source and one callback.
     - ``write::Test_UT_SP_014_PartialWrite``
     - PASS in supplied log / review pending
   * - UT-SP-015
     - SP-WRITE-005, SP-WRITE-006
     - Write with sufficient capacity; expect all bytes accepted in order and unchanged source.
     - ``write::Test_UT_SP_015_CompleteWrite``
     - PASS in supplied log / review pending
   * - UT-SP-016
     - SP-ERR-004, SP-ERR-006, SP-LIFE-005
     - Inject read/write IO errors with zero and nonzero valid counts; expect propagated status, exact count and unchanged active state.
     - ``read::Test_UT_SP_016_IoErrorWithoutProgress``; ``read::Test_UT_SP_016_IoErrorWithProgress``; ``write::Test_UT_SP_016_IoErrorWithoutProgress``; ``write::Test_UT_SP_016_IoErrorWithProgress``
     - PASS in supplied log / review pending
   * - UT-SP-017
     - SP-ERR-005
     - Mock reports requested size plus one without unsafe access; expect IO and zero count for read and write.
     - ``read::Test_UT_SP_031_InvalidReportedCount``; ``write::Test_UT_SP_031_InvalidReportedCount``
     - PASS in supplied log / review pending
   * - UT-SP-018
     - SP-DEINIT-001
     - Deinitialize a bound inactive instance; expect NOT_INITIALIZED and no callback.
     - ``deinit::Test_UT_SP_018_NotInitialized``
     - PASS in supplied log / review pending
   * - UT-SP-019
     - SP-DEINIT-002, SP-DEINIT-004, SP-LIFE-003
     - Deinitialize an active instance with mock OK; expect one callback and inactive state.
     - ``deinit::Test_UT_SP_019_DeinitializeSuccess``
     - PASS in supplied log / review pending
   * - UT-SP-020
     - SP-DEINIT-005, SP-ERR-004
     - Inject deinitialization BUSY and IO; expect propagated status and active state.
     - ``deinit::Test_UT_SP_020_BackendBusy``; ``deinit::Test_UT_SP_020_BackendIoError``
     - PASS in supplied log / review pending
   * - UT-SP-021
     - SP-LIFE-004
     - Initialize, deinitialize and initialize again; expect success and unchanged ops/context binding.
     - ``lifecycle::Test_UT_SP_021_Reinitialization``
     - PASS in supplied log / review pending
   * - UT-SP-022
     - SP-ERR-003
     - Combine invalid arguments and inactive state; verify validation precedence, including inactive zero-size requests.
     - ``deinit::Test_UT_SP_002_NullOperations``; ``deinit::Test_UT_SP_002_MissingCallbacks``; ``init::Test_UT_SP_002_NullOperations``; ``init::Test_UT_SP_002_MissingCallbacks``; ``read::Test_UT_SP_002_InvalidOperations``; ``read::Test_UT_SP_029_ValidationPrecedence``; ``write::Test_UT_SP_002_InvalidOperations``; ``write::Test_UT_SP_029_ValidationPrecedence``
     - PASS in supplied log / review pending
   * - UT-SP-023
     - SP-GEN-004, SP-LIFE-005
     - Bind two independent mock contexts; verify operations dispatch to the correct instance without cross-instance state changes.
     - ``lifecycle::Test_UT_SP_023_IndependentInstances``
     - PASS in supplied log / review pending
   * - UT-SP-024
     - SP-READ-005, SP-WRITE-005
     - Exercise successive partial transfers using the remaining buffer suffix; verify reconstructed byte stream has no duplicates or omissions.
     - ``lifecycle::Test_UT_SP_024_SuccessivePartialReads``; ``lifecycle::Test_UT_SP_024_SuccessivePartialWrites``
     - PASS in supplied log / review pending
   * - UT-SP-025
     - SP-REC-003, SP-INIT-004, SP-ERR-007
     - Inactive: inject Init IO, BUSY and INVALID_ARGUMENT separately; remain inactive, then inject OK and become active.
     - ``init::Test_UT_SP_025_RetryAfterFailure``
     - PASS in supplied log / review pending
   * - UT-SP-026
     - SP-REC-005, SP-DEINIT-005
     - Active: Deinit BUSY, remain active; Deinit OK, become inactive; Init OK, become active.
     - ``lifecycle::Test_UT_SP_026_RecoveryAfterBusy``
     - PASS in supplied log / review pending
   * - UT-SP-027
     - SP-ERR-001, SP-ERR-010
     - Unbound: invoke Init, Read, Write and Deinit with otherwise valid arguments; each returns INVALID_ARGUMENT without dispatch; transfer counts are zero.
     - ``lifecycle::Test_UT_SP_027_UnboundInstance``
     - PASS in supplied log / review pending
   * - UT-SP-028
     - SP-LIFE-003, SP-LIFE-004, SP-LIFE-005, SP-INIT-001, SP-DEINIT-001
     - Inactive: Init OK, repeated Init ALREADY_INITIALIZED, Read OK, Write OK, Deinit OK, repeated Deinit NOT_INITIALIZED, Init OK. Assert each state and callback delta.
     - ``lifecycle::Test_UT_SP_028_CompleteLifecycle``
     - PASS in supplied log / review pending
   * - UT-SP-029
     - SP-ERR-003, SP-ERR-008, SP-ERR-010
     - Exercise invalid ops with active and inactive flags, null counters, null buffers with nonzero size, inactive zero-size transfers and active zero-size transfers; verify precedence and no dispatch.
     - ``read::Test_UT_SP_009_ZeroCapacity``; ``read::Test_UT_SP_029_ValidationPrecedence``; ``write::Test_UT_SP_009_ZeroLength``; ``write::Test_UT_SP_029_ValidationPrecedence``
     - PASS in supplied log / review pending
   * - UT-SP-030
     - SP-ERR-004, SP-ERR-007, SP-LIFE-005
     - Parameterize Read and Write with all permitted callback statuses (OK, INVALID_ARGUMENT, IO), valid counts and applicable buffer effects; remain active. INVALID_ARGUMENT reports zero progress.
     - ``read::Test_UT_SP_010_EmptyRead``; ``read::Test_UT_SP_011_PartialRead``; ``read::Test_UT_SP_012_CompleteRead``; ``read::Test_UT_SP_016_IoErrorWithoutProgress``; ``read::Test_UT_SP_016_IoErrorWithProgress``; ``read::Test_UT_SP_030_BackendInvalidArgument``; ``write::Test_UT_SP_013_FullTxBuffer``; ``write::Test_UT_SP_014_PartialWrite``; ``write::Test_UT_SP_015_CompleteWrite``; ``write::Test_UT_SP_016_IoErrorWithoutProgress``; ``write::Test_UT_SP_016_IoErrorWithProgress``; ``write::Test_UT_SP_030_BackendInvalidArgument``
     - PASS in supplied log / review pending
   * - UT-SP-031
     - SP-ERR-005, SP-REC-010
     - Inject excessive counts with OK and IO for both transfers; expect IO and zero count, unchanged logical state; no automatic retry by the interface.
     - ``read::Test_UT_SP_031_InvalidReportedCount``; ``write::Test_UT_SP_031_InvalidReportedCount``
     - PASS in supplied log / review pending
   * - UT-SP-032
     - SP-ERR-007, SP-DEINIT-005, SP-REC-006
     - Active: inject Deinit INVALID_ARGUMENT and IO separately; preserve active flag and binding; subsequent mock OK transitions to inactive.
     - ``deinit::Test_UT_SP_032_BackendInvalidArgument``; ``deinit::Test_UT_SP_032_RetryAfterFailure``
     - PASS in supplied log / review pending
   * - RV-SP-001
     - SP-GEN-003, SP-MEM-002, SP-MEM-003, SP-CON-002
     - Review dependencies, storage declarations and allocation/synchronization calls; compile generic source on host without target libraries.
     - Procedure to be established
     - Not evidenced / pending
   * - RV-SP-002
     - SP-MEM-001, SP-MEM-004, SP-MEM-005, SP-CON-001
     - Review caller lifetime, ownership and serialization rules and their usage in integration code.
     - Procedure to be established
     - Not evidenced / pending
   * - IT-SP-001
     - SP-LIFE-001, SP-LIFE-002
     - Test concrete backend binding and active-instance recreation rejection, using a driver stub or target hardware.
     - Procedure to be established
     - Not evidenced / pending
   * - IT-SP-002
     - SP-LIFE-006
     - Inject backend initialization and deinitialization failures; verify safe resource state and retry behavior.
     - Procedure to be established
     - Not evidenced / pending
   * - IT-SP-003
     - SP-GEN-002, SP-READ-004 through SP-READ-006, SP-WRITE-004 through SP-WRITE-006
     - Verify UART loopback with binary data, partial transfers and FIFO boundary conditions.
     - Procedure to be established
     - Not evidenced / pending
   * - IT-SP-004
     - SP-DEINIT-003
     - Request deinitialization during transmission; verify BUSY, no discarded accepted data and successful retry after completion.
     - Procedure to be established
     - Not evidenced / pending
   * - IT-SP-005
     - SP-GEN-005, SP-MEM-004, SP-CON-003
     - Review and measure bounded transfer behavior; verify caller buffer lifetime and internal synchronization for each applicable backend.
     - Procedure to be established
     - Not evidenced / pending
   * - IT-SP-006
     - SP-ERR-004, SP-ERR-006
     - Inject supported UART receive/transmit error conditions and verify backend error and partial-progress semantics.
     - Procedure to be established
     - Not evidenced / pending
   * - IT-SP-007
     - SP-LIFE-007 through SP-LIFE-009, SP-ERR-009, SP-REC-001
     - Test unbound creation, inactive rebinding, active rejection, invalid configuration precedence and failed rebinding preservation; initialize and dispatch through the new binding.
     - Procedure to be established
     - Not evidenced / pending
   * - IT-SP-008
     - SP-REC-002 through SP-REC-006
     - Inject applicable initialization, transfer and deinitialization failures; verify actual resource invariants and retry after recovery.
     - Procedure to be established
     - Not evidenced / pending
   * - IT-SP-009
     - SP-REC-007
     - Verify successful deinitialization releases exclusive ownership and leaves no outstanding operations.
     - Procedure to be established
     - Not evidenced / pending
   * - RV-SP-003
     - SP-ERR-007, SP-REC-008 through SP-REC-010
     - Review callback status restrictions, recovery boundaries and caller handling of unknown progress.
     - Procedure to be established
     - Not evidenced / pending

Requirement-to-objective mapping
--------------------------------

Mappings below reproduce the contract links, including expanded ranges. Unmapped requirements require an explicit verification method; suggested methods are not approved contract changes.

.. list-table:: Normative requirements
   :header-rows: 1

   * - Requirement
     - Objectives / proposed method
     - Closure
   * - SP-GEN-001
     - Proposed: source/API review and applicable tests
     - Pending
   * - SP-GEN-002
     - UT-SP-011, UT-SP-014, IT-SP-003
     - Pending
   * - SP-GEN-003
     - RV-SP-001
     - Pending
   * - SP-GEN-004
     - UT-SP-002, UT-SP-023
     - Pending
   * - SP-GEN-005
     - IT-SP-005
     - Pending
   * - SP-LIFE-001
     - IT-SP-001
     - Pending
   * - SP-LIFE-002
     - IT-SP-001
     - Pending
   * - SP-LIFE-003
     - UT-SP-004, UT-SP-019, UT-SP-028
     - Pending
   * - SP-LIFE-004
     - UT-SP-021, UT-SP-028
     - Pending
   * - SP-LIFE-005
     - UT-SP-010, UT-SP-013, UT-SP-016, UT-SP-023, UT-SP-028, UT-SP-030
     - Pending
   * - SP-LIFE-006
     - IT-SP-002
     - Pending
   * - SP-LIFE-007
     - IT-SP-007
     - Pending
   * - SP-LIFE-008
     - IT-SP-007
     - Pending
   * - SP-LIFE-009
     - IT-SP-007
     - Pending
   * - SP-ERR-001
     - UT-SP-001, UT-SP-002, UT-SP-027
     - Pending
   * - SP-ERR-002
     - UT-SP-006, UT-SP-007
     - Pending
   * - SP-ERR-003
     - UT-SP-022, UT-SP-029
     - Pending
   * - SP-ERR-004
     - UT-SP-005, UT-SP-016, UT-SP-020, UT-SP-030, IT-SP-006
     - Pending
   * - SP-ERR-005
     - UT-SP-017, UT-SP-031
     - Pending
   * - SP-ERR-006
     - UT-SP-016, IT-SP-006
     - Pending
   * - SP-ERR-007
     - UT-SP-025, UT-SP-030, UT-SP-032, RV-SP-003
     - Pending
   * - SP-ERR-008
     - UT-SP-029
     - Pending
   * - SP-ERR-009
     - IT-SP-007
     - Pending
   * - SP-ERR-010
     - UT-SP-027, UT-SP-029
     - Pending
   * - SP-REC-001
     - IT-SP-007
     - Pending
   * - SP-REC-002
     - IT-SP-008
     - Pending
   * - SP-REC-003
     - UT-SP-025, IT-SP-008
     - Pending
   * - SP-REC-004
     - IT-SP-008
     - Pending
   * - SP-REC-005
     - UT-SP-026, IT-SP-008
     - Pending
   * - SP-REC-006
     - UT-SP-032, IT-SP-008
     - Pending
   * - SP-REC-007
     - IT-SP-009
     - Pending
   * - SP-REC-008
     - RV-SP-003
     - Pending
   * - SP-REC-009
     - RV-SP-003
     - Pending
   * - SP-REC-010
     - UT-SP-031, RV-SP-003
     - Pending
   * - SP-INIT-001
     - UT-SP-003, UT-SP-028
     - Pending
   * - SP-INIT-002
     - UT-SP-004
     - Pending
   * - SP-INIT-003
     - UT-SP-004
     - Pending
   * - SP-INIT-004
     - UT-SP-005, UT-SP-025
     - Pending
   * - SP-READ-001
     - UT-SP-007
     - Pending
   * - SP-READ-002
     - UT-SP-008
     - Pending
   * - SP-READ-003
     - UT-SP-009
     - Pending
   * - SP-READ-004
     - UT-SP-010, IT-SP-003
     - Pending
   * - SP-READ-005
     - UT-SP-011, UT-SP-012, UT-SP-024, IT-SP-003
     - Pending
   * - SP-READ-006
     - UT-SP-011, UT-SP-012, IT-SP-003
     - Pending
   * - SP-READ-007
     - UT-SP-011
     - Pending
   * - SP-WRITE-001
     - UT-SP-007
     - Pending
   * - SP-WRITE-002
     - UT-SP-008
     - Pending
   * - SP-WRITE-003
     - UT-SP-009
     - Pending
   * - SP-WRITE-004
     - UT-SP-013, IT-SP-003
     - Pending
   * - SP-WRITE-005
     - UT-SP-014, UT-SP-015, UT-SP-024, IT-SP-003
     - Pending
   * - SP-WRITE-006
     - UT-SP-014, UT-SP-015, IT-SP-003
     - Pending
   * - SP-WRITE-007
     - UT-SP-014
     - Pending
   * - SP-DEINIT-001
     - UT-SP-018, UT-SP-028
     - Pending
   * - SP-DEINIT-002
     - UT-SP-019
     - Pending
   * - SP-DEINIT-003
     - IT-SP-004
     - Pending
   * - SP-DEINIT-004

     - UT-SP-019
     - Pending
   * - SP-DEINIT-0
     - UT-SP-020, UT-SP-026, UT-SP-032
     - Pending
   * - SP-MEM-001
     - RV-SP-002
     - Pending
   * - SP-MEM-002
     - RV-SP-001
     - Pending
   * - SP-MEM-003
     - RV-SP-001
     - Pending
   * - SP-MEM-004
     - RV-SP-002, IT-SP-005
     - Pending
   * - SP-MEM-005
     - RV-SP-002
     - Pending
   * - SP-CON-001
     - RV-SP-002
     - Pending
   * - SP-CON-002
     - RV-SP-001
     - Pending
   * - SP-CON-003

     - IT-SP-005
     - Pending
   * - SP-VER-001
     - Proposed: verification process audit
     - Pending
   * - SP-VER-002
     - Proposed: verification process audit
     - Pending
   * - SP-VER-003
     - Proposed: verification process audit
     - Pending
   * - SP-VER-004
     - Proposed: verification process audit
     - Pending
   * - SP-VER-005
     - Proposed: verification process audit
     - Pending
   * - SP-VER-006
     - Proposed: verification process audit
     - Pending
   * - SP-VER-007
     - Proposed: verification process audit
     - Pending
   * - SP-VER-008
     - Proposed: verification process audit
     - Pending

Review checklist
----------------

* Audit each candidate procedure against the full expected scenario, not only its name.
* UT-SP-002: verify all five invalid operations-table configurations for each public operation.
* UT-SP-022/029: audit validation precedence and no-dispatch assertions.
* UT-SP-030: audit all permitted transfer statuses, counts and buffer effects.
* Record Git revision, clean/dirty state, tool versions, test logs, coverage reports and sanitizer evidence.
* Record integration and review results separately; do not mark them passed based on mock tests.
* Review requirements without explicit objective links and approve additional mappings.
