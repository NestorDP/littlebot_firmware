.. _pwm_internal_design:

PWM Driver Internal Design
==========================

:Status: Proposed baseline; pending review and hardware verification
:Source: PWM Driver Contract v0.1 (documentation redistribution)

State representation
--------------------

The proposed stateful C design contains a copied configuration, two logical
channel indices with independent stored duty and enable state, and an
initialized flag. Refer to :ref:`pwm_api` for the proposed declarations.
An implementation may include an internal resource owner pointer and
endpoint handling state. These are not externally mutable fields.

Observable lifecycle transitions are defined in :ref:`pwm_driver_contract`.

Initialization and rollback design
----------------------------------

The design must realize :ref:`PWM-INIT-001 <pwm-init-001>`, :ref:`PWM-INIT-002 <pwm-init-002>`, :ref:`PWM-INIT-003 <pwm-init-003>`, :ref:`PWM-INIT-004 <pwm-init-004>`, :ref:`PWM-INIT-005 <pwm-init-005>`, :ref:`PWM-CFG-001 <pwm-cfg-001>`, :ref:`PWM-CFG-002 <pwm-cfg-002>`, :ref:`PWM-CFG-003 <pwm-cfg-003>`. The exact finite readiness
timeout and rollback procedure are open decisions; do not assume a specific
register sequence or timeout value from this document. Only the composition
root controls lifecycle (see :ref:`pwm_firmware_integration`).

Duty conversion and channel independence
----------------------------------------

The ideal active duration is D times the physical period. The actual
conversion to compare values must account for up/down counting and
TivaWare API semantics. Endpoint handling may require a distinct hardware
mechanism; it must not stop the shared generator or affect the other output.
Glitch-free transitions are not guaranteed by this draft beyond the
initialization and disabled-output requirements. Transition behavior must
be characterized before motor integration.

Validation and shutdown implementation
--------------------------------------

The implementation is to follow the observable validation precedence and
operation matrix in :ref:`pwm_driver_contract`. Deinitialization requirements
are :ref:`PWM-DEINIT-001 <pwm-deinit-001>`, :ref:`PWM-DEINIT-002 <pwm-deinit-002>`, :ref:`PWM-DEINIT-003 <pwm-deinit-003>`, :ref:`PWM-DEINIT-004 <pwm-deinit-004>`. No RTOS locks, tasks or queues are owned by the
driver. Exact internal algorithms and hardware register sequences remain to
be reviewed against source and target behavior.

Open design decisions
---------------------

* Select and document a finite readiness timeout and rollback procedure.
* Confirm a feasible independent implementation of both duty endpoints.
* Confirm update latency and transition behavior; revise PWM-DUTY-008 if necessary before baseline approval.
