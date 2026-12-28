.. _pwm_verification_plan:

PWM Verification Plan
=====================

:Status: Proposed baseline; pending review and hardware verification
:Source: PWM Driver Contract v0.1 (documentation redistribution)

Scope and methods
-----------------

Verification methods: RV = review, UT = host unit test with a TivaWare
substitute where appropriate, IT = target integration test. Host tests
cannot establish physical waveform correctness.

Verification objectives
-----------------------

.. _rv-pwm-001:

RV-PWM-001
~~~~~~~~~~

Review abstraction, dependencies, storage and ownership.

Requirements: :ref:`PWM-GEN-001 <pwm-gen-001>`, :ref:`PWM-GEN-002 <pwm-gen-002>`, :ref:`PWM-GEN-003 <pwm-gen-003>`, :ref:`PWM-GEN-004 <pwm-gen-004>`, :ref:`PWM-GEN-005 <pwm-gen-005>`, :ref:`PWM-GEN-006 <pwm-gen-006>`, :ref:`PWM-OWN-003 <pwm-own-003>`, :ref:`PWM-OWN-004 <pwm-own-004>`, :ref:`PWM-OWN-005 <pwm-own-005>`.

.. _ut-pwm-001:

UT-PWM-001
~~~~~~~~~~

Init success, copied configuration, duplicate Init and second owner.

Requirements: :ref:`PWM-OWN-001 <pwm-own-001>`, :ref:`PWM-OWN-002 <pwm-own-002>`, :ref:`PWM-INIT-001 <pwm-init-001>`, :ref:`PWM-INIT-002 <pwm-init-002>`.

.. _ut-pwm-002:

UT-PWM-002
~~~~~~~~~~

Invalid pointers, channels, period, duty, NaN and infinities; precedence.

Requirements: :ref:`PWM-CFG-002 <pwm-cfg-002>`, :ref:`PWM-DUTY-001 <pwm-duty-001>`, :ref:`PWM-DUTY-002 <pwm-duty-002>`, :ref:`PWM-VAL-001 <pwm-val-001>`, :ref:`PWM-VAL-002 <pwm-val-002>`, :ref:`PWM-VAL-003 <pwm-val-003>`, :ref:`PWM-VAL-004 <pwm-val-004>`, :ref:`PWM-VAL-005 <pwm-val-005>`, :ref:`PWM-VAL-006 <pwm-val-006>`.

.. _ut-pwm-003:

UT-PWM-003
~~~~~~~~~~

Inject readiness timeout; verify rollback and retry.

Requirements: :ref:`PWM-INIT-003 <pwm-init-003>`, :ref:`PWM-INIT-004 <pwm-init-004>`, :ref:`PWM-ERR-001 <pwm-err-001>`.

.. _ut-pwm-004:

UT-PWM-004
~~~~~~~~~~

Verify independent command storage, readback and disabled updates.

Requirements: :ref:`PWM-DUTY-003 <pwm-duty-003>`, :ref:`PWM-DUTY-004 <pwm-duty-004>`, :ref:`PWM-DUTY-005 <pwm-duty-005>`, :ref:`PWM-CH-001 <pwm-ch-001>`, :ref:`PWM-CH-002 <pwm-ch-002>`, :ref:`PWM-CH-003 <pwm-ch-003>`, :ref:`PWM-CH-004 <pwm-ch-004>`.

.. _ut-pwm-005:

UT-PWM-005
~~~~~~~~~~

Verify lifecycle transitions, idempotence, deinit and ownership reuse.

Requirements: :ref:`PWM-CH-003 <pwm-ch-003>`, :ref:`PWM-DEINIT-001 <pwm-deinit-001>`, :ref:`PWM-DEINIT-002 <pwm-deinit-002>`, :ref:`PWM-DEINIT-003 <pwm-deinit-003>`, :ref:`PWM-DEINIT-004 <pwm-deinit-004>`.

.. _it-pwm-001:

IT-PWM-001
~~~~~~~~~~

Measure startup, disabled and shutdown pin states with motor power isolated.

Requirements: :ref:`PWM-INIT-002 <pwm-init-002>`, :ref:`PWM-INIT-005 <pwm-init-005>`, :ref:`PWM-CH-005 <pwm-ch-005>`, :ref:`PWM-DEINIT-001 <pwm-deinit-001>`, :ref:`PWM-DEINIT-002 <pwm-deinit-002>`, :ref:`PWM-DEINIT-003 <pwm-deinit-003>`, :ref:`PWM-DEINIT-004 <pwm-deinit-004>`.

.. _it-pwm-002:

IT-PWM-002
~~~~~~~~~~

Measure period and duty at 0, 0.25, 0.5, 0.75, 1 and near endpoints.

Requirements: :ref:`PWM-CFG-001 <pwm-cfg-001>`, :ref:`PWM-CFG-002 <pwm-cfg-002>`, :ref:`PWM-CFG-003 <pwm-cfg-003>`, :ref:`PWM-DUTY-006 <pwm-duty-006>`, :ref:`PWM-DUTY-007 <pwm-duty-007>`, :ref:`PWM-DUTY-008 <pwm-duty-008>`.

.. _it-pwm-003:

IT-PWM-003
~~~~~~~~~~

Change and disable each channel while the other is operating; measure both.

Requirements: :ref:`PWM-DUTY-003 <pwm-duty-003>`, :ref:`PWM-CH-001 <pwm-ch-001>`, :ref:`PWM-CH-002 <pwm-ch-002>`, :ref:`PWM-CH-004 <pwm-ch-004>`, :ref:`PWM-CH-005 <pwm-ch-005>`.

.. _it-pwm-004:

IT-PWM-004
~~~~~~~~~~

Characterize transitions, including endpoints and re-enable with stored duty.

Requirements: :ref:`PWM-DUTY-006 <pwm-duty-006>`, :ref:`PWM-DUTY-007 <pwm-duty-007>`, :ref:`PWM-DUTY-008 <pwm-duty-008>`, :ref:`PWM-CH-003 <pwm-ch-003>`, :ref:`PWM-CH-004 <pwm-ch-004>`, :ref:`PWM-CH-005 <pwm-ch-005>`.

.. _rv-pwm-002:

RV-PWM-002
~~~~~~~~~~

Review synchronization, lifecycle ownership and fault recovery integration.

Requirements: :ref:`PWM-OWN-003 <pwm-own-003>`, :ref:`PWM-OWN-004 <pwm-own-004>`, :ref:`PWM-OWN-005 <pwm-own-005>`, :ref:`PWM-ERR-002 <pwm-err-002>`, :ref:`PWM-CON-001 <pwm-con-001>`, :ref:`PWM-CON-002 <pwm-con-002>`, :ref:`PWM-CON-003 <pwm-con-003>`, :ref:`PWM-CON-004 <pwm-con-004>`, :ref:`PWM-CON-005 <pwm-con-005>`.

.. _it-pwm-005:

IT-PWM-005
~~~~~~~~~~

Exercise serialized access from both motor tasks and controlled shutdown.

Requirements: :ref:`PWM-CH-002 <pwm-ch-002>`, :ref:`PWM-CON-001 <pwm-con-001>`, :ref:`PWM-CON-002 <pwm-con-002>`, :ref:`PWM-CON-003 <pwm-con-003>`, :ref:`PWM-CON-004 <pwm-con-004>`, :ref:`PWM-CON-005 <pwm-con-005>`.

Evidence and acceptance
-----------------------

Record the exact source revision, toolchain, TivaWare version, target
configuration, measured results and pass/fail evidence. Waveform tests
shall use an oscilloscope or suitable logic analyzer and account for
instrument uncertainty. Begin with motor power isolated.

The contract is accepted only after these decisions are resolved and
reviewed. Implementation acceptance additionally requires successful build,
review, unit and target verification of applicable requirements. No
hardware test or source-code audit is claimed by this draft.

Prerequisites and open decisions
--------------------------------

Review open decisions in :ref:`pwm_hardware_configuration`,
:ref:`pwm_internal_design` and :ref:`pwm_hardware_allocation`. Complete the
verification plan and requirements traceability review before approval.
The initial mapping is expanded in :ref:`pwm_traceability_matrix`; coverage
of an identifier does not establish sufficiency or completion of a test.
