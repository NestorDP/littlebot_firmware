.. _adr_012:

ADR-012: Motor Hardware Backend Composition
===========================================



:Status: Proposed
:Priority: High
:Scope: Littlebot firmware

Context
-------

The TM4C123 motor hardware implementation needs PWM generation, direction
and enable signals, and encoder acquisition. The PWM generator may be
shared between the left and right motors, while each motor has independent
channel assignment and feedback resources. The motor backend is the
integration point between the generic motor interface and these concrete
hardware services.

Decision Drivers
----------------

* Separation of motor behavior from peripheral implementation.
* Reuse of PWM and encoder drivers.
* Correct lifecycle ownership of shared hardware.
* Independent motor channel operation and explicit dependency injection.
* Verification of actuation and feedback integration.

Considered Alternatives
-----------------------

* Implement every peripheral operation inside each motor backend:
  duplicates hardware logic and risks conflicting shared-resource control.
* Expose all peripheral drivers to the functional motor controller:
  breaks hardware independence.
* Compose the backend from focused drivers and device-specific GPIO:
  keeps the generic interface independent and centralizes integration.

Decision
--------

Adopt component composition for the TM4C123 motor hardware backend.
Each motor backend implements the generic MotorDriver contract and
uses a shared or dedicated PWM driver as allocated by the system, a
configured encoder driver, and direction/enable GPIO operations as
required by the hardware.

::

   MotorDriver interface
           ^
           | implements
   TM4C123 motor backend
      |        |         |
      v        v         v
    PWM     Encoder    GPIO
   driver    driver    signals

Low-level drivers own their defined hardware responsibilities. The motor
backend coordinates them to realize motor-specific actuation and
feedback semantics rather than reproducing their internal logic.

Ownership and Composition Root
------------------------------

The composition root provides motor instance storage and binds the
appropriate dependencies. The owner of a shared PWM generator
coordinates initialization and deinitialization. Motor backends may
borrow its designated channel; they must not stop or reconfigure the
shared generator in a manner that affects the other motor.

The dependency graph determines initialization and rollback order.
Shutdown must quiesce consumers before releasing resources. Ownership
of encoder instances and motor GPIO must be recorded in the corresponding
component design.

Behavior and Control Boundary
-----------------------------

The backend coordinates motor-specific direction and output behavior
within the device's requirements and translates feedback from the
encoder driver into the documented motor interface semantics.

Direction changes, inactive output behavior, braking/coasting,
synchronization and failure response must be specified and verified
against the actual motor driver hardware. Zero PWM alone is not proof
of a safe motor state. The closed-loop wheel controller and its
scheduling policy remain separate unless explicitly justified by a
future architectural decision.

Consequences
------------

Positive Consequences
~~~~~~~~~~~~~~~~~~~~~

* Reusable hardware drivers with cohesive motor integration.
* Reduced duplication of PWM and encoder management.
* Explicit resource ownership across left and right motors.
* Independent tests of composition and motor-specific behavior.

Negative Consequences
~~~~~~~~~~~~~~~~~~~~~

* Shared resources require coordination and synchronization.
* Initialization and failure recovery span multiple dependencies.
* Incorrect configuration or direction sequencing can cause unsafe
  hardware behavior and requires target verification.
* More component relationships must be maintained consistently.

Related Decisions
-----------------

* ADR-005: Platform-Specific Hardware Backend Isolation.
* ADR-009: Shared PWM Driver and Resource Ownership (reserved).
* :ref:`adr_010`.
* :ref:`adr_011`.
* :ref:`adr_013`.
* :ref:`adr_014`.
* :ref:`adr_015`.
