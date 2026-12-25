.. _adr_pwm_driver_architecture:

ADR-008: Shared PWM Driver and Resource Ownership
=================================================

:Status: Proposed retrospective record; pending review
:Identifier: Provisional; reconcile with the existing ADR index

Context
-------

Both motor outputs are allocated to a shared PWM generator. The design must manage generator-wide configuration and lifecycle while supporting independent channel commands. The original contract defines this allocation and ownership model, but does not record a formal alternatives analysis.

Decision drivers
----------------

* Independent channel operation.
* Single ownership of shared generator resources.
* Separation of motor semantics from PWM generation.
* Caller-managed storage and RTOS-independent driver behavior.
* Host verification and explicit hardware integration responsibilities.

Alternatives considered (reconstructed for review)
--------------------------------------------------

* Motor-owned PWM configuration: simpler local ownership, but shared generator configuration could conflict or be duplicated.
* Shared stateful C driver (Pattern A): explicit instance and common lifecycle, with independent channel commands; requires coordination of callers.
* Platform-independent PWM interface with interchangeable backends (Pattern B): useful if multiple PWM implementations are required, at the cost of another abstraction. Its adoption is not part of the existing PWM baseline.

Decision
--------

Use a shared stateful TM4C123 PWM driver with caller-owned storage and one owner of the fixed generator. Keep motor-specific behavior outside the PWM driver. The composition root manages lifecycle; callers serialize operations. The architectural arrangement is documented in :ref:`pwm_firmware_integration`.

Consequences
------------

* Shared configuration is centralized; channel use remains separate.
* The driver can be verified independently of FreeRTOS and motor control.
* Integration must ensure exclusive ownership, clock coordination and serialized access.
* Fixed peripheral allocation limits simultaneous independent instances; alternative hardware backends are not provided by this decision.
* Electrical behavior, timing and fault recovery still require target verification.

Related documents
-----------------

* :ref:`pwm_requirements`
* :ref:`pwm_driver_contract`
* :ref:`pwm_hardware_configuration`
* :ref:`pwm_verification_plan`

Consult the existing Littlebot C abstraction standard (Patterns A and B), motor subsystem architecture and SerialPort contract. The alternatives and rationale above are proposed explanations inferred from the original contract, not a historical record of deliberation.
