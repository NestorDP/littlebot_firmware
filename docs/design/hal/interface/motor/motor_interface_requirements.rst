.. _motor-interface-requirements:

Motor Interface Requirements
============================

:Revision: 0.1
:Status: Proposed; no test results asserted

The MD requirements are new portable requirements; they do not rename,
relocate or supersede any of the 25 accepted v0.3 direct-driver identifiers
in :ref:`motor-requirements`. The latter still govern concrete direct API,
hardware ownership/ordering, mapping and recovery. Similar semantics at
both layers are distinct obligations (generic validation/dispatch vs direct
backend behavior); the adapter specializes the portable contract.
The proposed MOTOR-FB and MOTOR-ADP requirements reference the applicable
MD parents. See :ref:`motor-interface-contract`,
:ref:`motor-interface-design` and :ref:`motor-interface-verification-plan`.

.. list-table::
   :header-rows: 1
   :widths: 20 62 18

   * - ID
     - Requirement
     - Planned objectives
   * - MD-API-001
     - The portable interface shall expose Bind, Unbind and five control/feedback operations using an immutable complete operations table and opaque borrowed context; it shall not depend on target or RTOS headers.
     - RV-MD-001, UT-MD-001
   * - MD-LIFE-001
     - The root shall provide valid zero-initialized view storage and a live operational backend with stable context/table until unbinding; generic Bind shall not initialize hardware or assert readiness.
     - RV-MD-002, UT-MD-001
   * - MD-LIFE-002
     - Bind shall validate supplied pointers and all callbacks before view state, accept only unbound views, reject valid bound views with ALREADY_INITIALIZED and malformed views with INVALID_ARGUMENT, leaving rejected views unchanged.
     - UT-MD-001, UT-MD-002
   * - MD-LIFE-003
     - Unbind shall clear both pointers only for a valid bound view and shall invoke no callback or hardware lifecycle function; the root shall quiesce users and unbind before backend Deinit.
     - UT-MD-001, RV-MD-002
   * - MD-VAL-001
     - Public operations shall validate operation-specific arguments, then self and binding including all five callbacks; reject unbound or malformed view with NOT_INITIALIZED or INVALID_ARGUMENT respectively, with no dispatch.
     - UT-MD-002
   * - MD-EFF-001
     - SetEffort shall accept finite normalized input in [-1, 1] for dispatch, rejecting invalid range, NaN and infinities without side effects in the interface.
     - UT-MD-003
   * - MD-EFF-002
     - Conforming backends shall interpret positive/negative effort as configured forward/reverse and signed zero as coast; GetEffort shall return last successfully accepted logical command and Stop shall request coast with logical effort cleared on successful completion.
     - UT-MD-004, CT-MD-004
   * - MD-ERR-001
     - The generic layer shall dispatch exactly once on valid bound operations, preserve binding and propagate callback status unchanged without retrying, applying hardware recovery or latching hardware state.
     - UT-MD-004, UT-MD-005
   * - MD-ERR-002
     - GetEffort and Sample shall commit caller output only after OK, even if a callback modifies temporary outputs before reporting error.
     - UT-MD-005, UT-MD-006
   * - MD-ERR-003
     - Integration shall distinguish transient/rejection statuses from fatal backend dependency errors and independently inhibit actuation and coordinate backend recovery on fatal failure; interface shall not imply standstill or automatic recovery.
     - RV-MD-002, CT-MD-006
   * - MD-FB-001
     - Sample shall forward the provided monotonic timestamp unchanged and on OK expose one coherent signed relative wheel sample; NOT_READY or errors shall not publish a sample or fabricated zero velocity.
     - UT-MD-006, CT-MD-003
   * - MD-FB-002
     - Conforming backends shall publish the defined count/time/radian/radian-per-second quantities with measured or inferred direction provenance and document relative origin and timing constraints.
     - UT-MD-006, CT-MD-003
   * - MD-FB-003
     - SetDirectionHint shall validate the two named hints before dispatch; a conforming backend shall report UNSUPPORTED if hints are unavailable and distinguish inferred sign from measured direction or actuation.
     - UT-MD-007, CT-MD-005
   * - MD-CTL-001
     - The root shall enforce nonzero-actuation prerequisites including feedback freshness, deadlines, physical inhibit, reversal protection and safe changed-hint preconditions; actual timing and hardware recovery are backend/system obligations.
     - RV-MD-002, CT-MD-004, CT-MD-005
   * - MD-MEM-001
     - View, context and operations table lifetime shall be maintained by the caller; no dynamic allocation or retained caller/temporary output pointers; output storage must be live, writable and non-overlapping.
     - RV-MD-001, RV-MD-002, UT-MD-005
   * - MD-CON-001
     - The caller shall serialize binding and all operations including related direct/backend shared-resource operations; no generic ISR-safety guarantee or internal RTOS locking.
     - RV-MD-001, RV-MD-002
   * - MD-VER-001
     - The generic production interface shall be verified independently on the host using deterministic mocks and applicable cases mapped to requirements; adapter and hardware evidence shall be separate.
     - RV-MD-003, UT-MD-001
