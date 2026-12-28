.. _pwm_traceability_matrix:

PWM Requirements Traceability Matrix
====================================

:Status: Proposed baseline; pending review and hardware verification
:Source: PWM Driver Contract v0.1 (documentation redistribution)

The matrix expands the original initial verification objective mapping into
one row per requirement. All verification statuses are pending; no test
results were supplied. Review sufficiency and acceptance criteria before
baseline approval. See :ref:`pwm_verification_plan` for objectives.

.. list-table:: Requirement-to-verification mapping
   :header-rows: 1
   :widths: 30 50 20

   * - Requirement
     - Planned verification objectives
     - Evidence status
   * - :ref:`PWM-GEN-001 <pwm-gen-001>`
     - :ref:`RV-PWM-001 <rv-pwm-001>`
     - Pending
   * - :ref:`PWM-GEN-002 <pwm-gen-002>`
     - :ref:`RV-PWM-001 <rv-pwm-001>`
     - Pending
   * - :ref:`PWM-GEN-003 <pwm-gen-003>`
     - :ref:`RV-PWM-001 <rv-pwm-001>`
     - Pending
   * - :ref:`PWM-GEN-004 <pwm-gen-004>`
     - :ref:`RV-PWM-001 <rv-pwm-001>`
     - Pending
   * - :ref:`PWM-GEN-005 <pwm-gen-005>`
     - :ref:`RV-PWM-001 <rv-pwm-001>`
     - Pending
   * - :ref:`PWM-GEN-006 <pwm-gen-006>`
     - :ref:`RV-PWM-001 <rv-pwm-001>`
     - Pending
   * - :ref:`PWM-OWN-001 <pwm-own-001>`
     - :ref:`UT-PWM-001 <ut-pwm-001>`
     - Pending
   * - :ref:`PWM-OWN-002 <pwm-own-002>`
     - :ref:`UT-PWM-001 <ut-pwm-001>`
     - Pending
   * - :ref:`PWM-OWN-003 <pwm-own-003>`
     - :ref:`RV-PWM-001 <rv-pwm-001>`, :ref:`RV-PWM-002 <rv-pwm-002>`
     - Pending
   * - :ref:`PWM-OWN-004 <pwm-own-004>`
     - :ref:`RV-PWM-001 <rv-pwm-001>`, :ref:`RV-PWM-002 <rv-pwm-002>`
     - Pending
   * - :ref:`PWM-OWN-005 <pwm-own-005>`
     - :ref:`RV-PWM-001 <rv-pwm-001>`, :ref:`RV-PWM-002 <rv-pwm-002>`
     - Pending
   * - :ref:`PWM-INIT-001 <pwm-init-001>`
     - :ref:`UT-PWM-001 <ut-pwm-001>`
     - Pending
   * - :ref:`PWM-INIT-002 <pwm-init-002>`
     - :ref:`UT-PWM-001 <ut-pwm-001>`, :ref:`IT-PWM-001 <it-pwm-001>`
     - Pending
   * - :ref:`PWM-INIT-003 <pwm-init-003>`
     - :ref:`UT-PWM-003 <ut-pwm-003>`
     - Pending
   * - :ref:`PWM-INIT-004 <pwm-init-004>`
     - :ref:`UT-PWM-003 <ut-pwm-003>`
     - Pending
   * - :ref:`PWM-INIT-005 <pwm-init-005>`
     - :ref:`IT-PWM-001 <it-pwm-001>`
     - Pending
   * - :ref:`PWM-CFG-001 <pwm-cfg-001>`
     - :ref:`IT-PWM-002 <it-pwm-002>`
     - Pending
   * - :ref:`PWM-CFG-002 <pwm-cfg-002>`
     - :ref:`UT-PWM-002 <ut-pwm-002>`, :ref:`IT-PWM-002 <it-pwm-002>`
     - Pending
   * - :ref:`PWM-CFG-003 <pwm-cfg-003>`
     - :ref:`IT-PWM-002 <it-pwm-002>`
     - Pending
   * - :ref:`PWM-DUTY-001 <pwm-duty-001>`
     - :ref:`UT-PWM-002 <ut-pwm-002>`
     - Pending
   * - :ref:`PWM-DUTY-002 <pwm-duty-002>`
     - :ref:`UT-PWM-002 <ut-pwm-002>`
     - Pending
   * - :ref:`PWM-DUTY-003 <pwm-duty-003>`
     - :ref:`UT-PWM-004 <ut-pwm-004>`, :ref:`IT-PWM-003 <it-pwm-003>`
     - Pending
   * - :ref:`PWM-DUTY-004 <pwm-duty-004>`
     - :ref:`UT-PWM-004 <ut-pwm-004>`
     - Pending
   * - :ref:`PWM-DUTY-005 <pwm-duty-005>`
     - :ref:`UT-PWM-004 <ut-pwm-004>`
     - Pending
   * - :ref:`PWM-DUTY-006 <pwm-duty-006>`
     - :ref:`IT-PWM-002 <it-pwm-002>`, :ref:`IT-PWM-004 <it-pwm-004>`
     - Pending
   * - :ref:`PWM-DUTY-007 <pwm-duty-007>`
     - :ref:`IT-PWM-002 <it-pwm-002>`, :ref:`IT-PWM-004 <it-pwm-004>`
     - Pending
   * - :ref:`PWM-DUTY-008 <pwm-duty-008>`
     - :ref:`IT-PWM-002 <it-pwm-002>`, :ref:`IT-PWM-004 <it-pwm-004>`
     - Pending
   * - :ref:`PWM-CH-001 <pwm-ch-001>`
     - :ref:`UT-PWM-004 <ut-pwm-004>`, :ref:`IT-PWM-003 <it-pwm-003>`
     - Pending
   * - :ref:`PWM-CH-002 <pwm-ch-002>`
     - :ref:`UT-PWM-004 <ut-pwm-004>`, :ref:`IT-PWM-003 <it-pwm-003>`, :ref:`IT-PWM-005 <it-pwm-005>`
     - Pending
   * - :ref:`PWM-CH-003 <pwm-ch-003>`
     - :ref:`UT-PWM-004 <ut-pwm-004>`, :ref:`UT-PWM-005 <ut-pwm-005>`, :ref:`IT-PWM-004 <it-pwm-004>`
     - Pending
   * - :ref:`PWM-CH-004 <pwm-ch-004>`
     - :ref:`UT-PWM-004 <ut-pwm-004>`, :ref:`IT-PWM-003 <it-pwm-003>`, :ref:`IT-PWM-004 <it-pwm-004>`
     - Pending
   * - :ref:`PWM-CH-005 <pwm-ch-005>`
     - :ref:`IT-PWM-001 <it-pwm-001>`, :ref:`IT-PWM-003 <it-pwm-003>`, :ref:`IT-PWM-004 <it-pwm-004>`
     - Pending
   * - :ref:`PWM-VAL-001 <pwm-val-001>`
     - :ref:`UT-PWM-002 <ut-pwm-002>`
     - Pending
   * - :ref:`PWM-VAL-002 <pwm-val-002>`
     - :ref:`UT-PWM-002 <ut-pwm-002>`
     - Pending
   * - :ref:`PWM-VAL-003 <pwm-val-003>`
     - :ref:`UT-PWM-002 <ut-pwm-002>`
     - Pending
   * - :ref:`PWM-VAL-004 <pwm-val-004>`
     - :ref:`UT-PWM-002 <ut-pwm-002>`
     - Pending
   * - :ref:`PWM-VAL-005 <pwm-val-005>`
     - :ref:`UT-PWM-002 <ut-pwm-002>`
     - Pending
   * - :ref:`PWM-VAL-006 <pwm-val-006>`
     - :ref:`UT-PWM-002 <ut-pwm-002>`
     - Pending
   * - :ref:`PWM-ERR-001 <pwm-err-001>`
     - :ref:`UT-PWM-003 <ut-pwm-003>`
     - Pending
   * - :ref:`PWM-ERR-002 <pwm-err-002>`
     - :ref:`RV-PWM-002 <rv-pwm-002>`
     - Pending
   * - :ref:`PWM-DEINIT-001 <pwm-deinit-001>`
     - :ref:`UT-PWM-005 <ut-pwm-005>`, :ref:`IT-PWM-001 <it-pwm-001>`
     - Pending
   * - :ref:`PWM-DEINIT-002 <pwm-deinit-002>`
     - :ref:`UT-PWM-005 <ut-pwm-005>`, :ref:`IT-PWM-001 <it-pwm-001>`
     - Pending
   * - :ref:`PWM-DEINIT-003 <pwm-deinit-003>`
     - :ref:`UT-PWM-005 <ut-pwm-005>`, :ref:`IT-PWM-001 <it-pwm-001>`
     - Pending
   * - :ref:`PWM-DEINIT-004 <pwm-deinit-004>`
     - :ref:`UT-PWM-005 <ut-pwm-005>`, :ref:`IT-PWM-001 <it-pwm-001>`
     - Pending
   * - :ref:`PWM-CON-001 <pwm-con-001>`
     - :ref:`RV-PWM-002 <rv-pwm-002>`, :ref:`IT-PWM-005 <it-pwm-005>`
     - Pending
   * - :ref:`PWM-CON-002 <pwm-con-002>`
     - :ref:`RV-PWM-002 <rv-pwm-002>`, :ref:`IT-PWM-005 <it-pwm-005>`
     - Pending
   * - :ref:`PWM-CON-003 <pwm-con-003>`
     - :ref:`RV-PWM-002 <rv-pwm-002>`, :ref:`IT-PWM-005 <it-pwm-005>`
     - Pending
   * - :ref:`PWM-CON-004 <pwm-con-004>`
     - :ref:`RV-PWM-002 <rv-pwm-002>`, :ref:`IT-PWM-005 <it-pwm-005>`
     - Pending
   * - :ref:`PWM-CON-005 <pwm-con-005>`
     - :ref:`RV-PWM-002 <rv-pwm-002>`, :ref:`IT-PWM-005 <it-pwm-005>`
     - Pending
