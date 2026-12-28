.. _wheel-task-traceability-matrix:

Wheel Task Traceability Matrix
==============================

:Revision: 0.1
:Status: Proposed mappings; all execution pending

Canonical normative text: :ref:`wheel-task-requirements`.
Objective definitions: :ref:`wheel-task-verification-plan`.
MD identifiers reference the proposed Motor interface baseline. SC references
are proposed functionality requirements; upstream formal SRS IDs remain TBD.
Mapped denotes planned coverage, not acceptance.

.. list-table::
   :header-rows: 1
   :widths: 24 32 29 15

   * - Requirement
     - Parent / related obligation
     - Planned objectives
     - Execution
   * - :ref:`WT-ARCH-001 <wt-arch-001>`
     - SC-LIFE-001
     - RV-WT-001, UT-WT-001
     - Not run
   * - :ref:`WT-ARCH-002 <wt-arch-002>`
     - SC-ARCH-001
     - RV-WT-001, CT-WT-001
     - Not run
   * - :ref:`WT-LIFE-001 <wt-life-001>`
     - SC-LIFE-001, MD-LIFE-001
     - UT-WT-001, IT-WT-001
     - Not run
   * - :ref:`WT-LIFE-002 <wt-life-002>`
     - SC-LIFE-003, SC-ACT-001
     - UT-WT-002, CT-WT-001
     - Not run
   * - :ref:`WT-CMD-001 <wt-cmd-001>`
     - SC-CMD-001
     - UT-WT-002, UT-WT-003
     - Not run
   * - :ref:`WT-CMD-002 <wt-cmd-002>`
     - SC-CMD-001
     - UT-WT-003
     - Not run
   * - :ref:`WT-CMD-003 <wt-cmd-003>`
     - SC-ACT-002, SC-LIFE-003
     - UT-WT-003, CT-WT-002
     - Not run
   * - :ref:`WT-TIME-001 <wt-time-001>`
     - SC-FB-001, SC-ALG-001
     - UT-WT-004, IT-WT-002
     - Not run
   * - :ref:`WT-TIME-002 <wt-time-002>`
     - SC-FB-002, SC-CON-001, SC-VER-001
     - RV-WT-002, IT-WT-002
     - Not run
   * - :ref:`WT-TIME-003 <wt-time-003>`
     - SC-ERR-002
     - UT-WT-004, IT-WT-002
     - Not run
   * - :ref:`WT-CON-001 <wt-con-001>`
     - MD-CON-001, SC-CON-001
     - UT-WT-005, IT-WT-003
     - Not run
   * - :ref:`WT-CON-002 <wt-con-002>`
     - SC-CON-001
     - RV-WT-001, UT-WT-005
     - Not run
   * - :ref:`WT-DIR-001 <wt-dir-001>`
     - SC-DIR-001, SC-ACT-001
     - UT-WT-006, CT-WT-002
     - Not run
   * - :ref:`WT-STAT-001 <wt-stat-001>`
     - SC-OUT-001
     - UT-WT-007, CT-WT-001
     - Not run
   * - :ref:`WT-STAT-002 <wt-stat-002>`
     - SC-CON-001, SC-ERR-002
     - UT-WT-007, IT-WT-003
     - Not run
   * - :ref:`WT-ERR-001 <wt-err-001>`
     - SC-ERR-002, MD-ERR-003, MD-CTL-001
     - UT-WT-005, UT-WT-008, IT-WT-004
     - Not run
   * - :ref:`WT-LIFE-003 <wt-life-003>`
     - SC-LIFE-003, MD-LIFE-003
     - UT-WT-008, IT-WT-004
     - Not run
   * - :ref:`WT-IPC-001 <wt-ipc-001>`
     - WT-CMD-001, WT-STAT-001; upstream SRS TBD
     - RV-WT-002, CT-WT-003
     - Not run
   * - :ref:`WT-VER-001 <wt-ver-001>`
     - SC-VER-001
     - RV-WT-003, IT-WT-002, IT-WT-004
     - Not run
