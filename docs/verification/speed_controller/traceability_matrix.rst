.. _speed-controller-traceability-matrix:

Speed Controller Traceability Matrix
====================================

:Revision: 0.1
:Status: Proposed mappings; all execution pending

Canonical normative text: :ref:`speed-controller-requirements`.
Objective definitions: :ref:`speed-controller-verification-plan`.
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
   * - :ref:`SC-ARCH-001 <sc-arch-001>`
     - MD-API-001
     - RV-SC-001, UT-SC-001
     - Not run
   * - :ref:`SC-LIFE-001 <sc-life-001>`
     - MD-LIFE-001, MD-LIFE-003, MD-MEM-001
     - UT-SC-001, CT-SC-001
     - Not run
   * - :ref:`SC-LIFE-002 <sc-life-002>`
     - MD-VAL-001
     - UT-SC-001
     - Not run
   * - :ref:`SC-LIFE-003 <sc-life-003>`
     - MD-ERR-003, MD-CTL-001
     - UT-SC-002, CT-SC-003
     - Not run
   * - :ref:`SC-CMD-001 <sc-cmd-001>`
     - MD-EFF-001, MD-CTL-001
     - UT-SC-003, CT-SC-002
     - Not run
   * - :ref:`SC-FB-001 <sc-fb-001>`
     - MD-FB-001, MD-FB-002
     - UT-SC-004, CT-SC-001
     - Not run
   * - :ref:`SC-FB-002 <sc-fb-002>`
     - MD-FB-001, MD-FB-002, MD-CTL-001
     - UT-SC-004, UT-SC-005
     - Not run
   * - :ref:`SC-ALG-001 <sc-alg-001>`
     - Proposed functional model; upstream SRS TBD
     - UT-SC-006
     - Not run
   * - :ref:`SC-ALG-002 <sc-alg-002>`
     - MD-EFF-001, MD-EFF-002
     - UT-SC-006, UT-SC-007
     - Not run
   * - :ref:`SC-ALG-003 <sc-alg-003>`
     - MD-ERR-001, MD-ERR-003
     - UT-SC-007, UT-SC-008
     - Not run
   * - :ref:`SC-ACT-001 <sc-act-001>`
     - MD-CTL-001, MD-ERR-001
     - UT-SC-003, UT-SC-009, CT-SC-002
     - Not run
   * - :ref:`SC-ACT-002 <sc-act-002>`
     - MD-EFF-002, MD-ERR-003
     - UT-SC-002, UT-SC-008
     - Not run
   * - :ref:`SC-DIR-001 <sc-dir-001>`
     - MD-FB-003, MD-CTL-001
     - UT-SC-009, CT-SC-002
     - Not run
   * - :ref:`SC-ERR-001 <sc-err-001>`
     - MD-ERR-001, MD-ERR-003
     - UT-SC-005, UT-SC-008, CT-SC-003
     - Not run
   * - :ref:`SC-ERR-002 <sc-err-002>`
     - MD-ERR-003, MD-CTL-001
     - UT-SC-008, CT-SC-003
     - Not run
   * - :ref:`SC-OUT-001 <sc-out-001>`
     - MD-ERR-002, MD-FB-001
     - UT-SC-004, UT-SC-008, CT-SC-001
     - Not run
   * - :ref:`SC-CON-001 <sc-con-001>`
     - MD-CON-001, MD-MEM-001
     - RV-SC-001, IT-SC-002
     - Not run
   * - :ref:`SC-VER-001 <sc-ver-001>`
     - MD-VER-001; upstream SRS TBD
     - RV-SC-002, IT-SC-001, IT-SC-002
     - Not run
