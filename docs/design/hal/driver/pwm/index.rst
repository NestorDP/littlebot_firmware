.. _pwm_design:

PWM Driver Design
=================

:Component: pwm_tm4c123_tivaware
:Version: 0.1 (reorganized)
:Project: Littlebot Firmware
:Layer: Hardware abstraction layer / hardware drivers
:Abstraction: Pattern A: stateful C module

:Status: Proposed baseline; pending review and hardware verification
:Source: PWM Driver Contract v0.1 (documentation redistribution)

Purpose and scope
-----------------

This design specification defines the behavior of the shared TM4C123 PWM driver used by
both motor drivers. It specifies observable behavior rather than prescribing
register-level implementation details. The driver provides PWM generation,
channel configuration and lifecycle management. Motor direction, effort
mapping, braking, velocity control, encoder acquisition and RTOS scheduling
are outside its scope.

.. toctree::
   :maxdepth: 1

   pwm_requirements
   pwm_interface_contract
   pwm_internal_design
   pwm_hardware_configuration

Related engineering documents
-----------------------------

* Requirements: :ref:`pwm_requirements`
* Hardware configuration: :ref:`pwm_hardware_configuration`
* Decision: :ref:`adr_pwm_driver_architecture`
* Verification: :ref:`pwm_verification_plan`
* API: :ref:`pwm_api`
