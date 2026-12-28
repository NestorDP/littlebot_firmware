.. _motor-interface-design:

Motor Interface Design
======================

:Revision: 0.1
:Status: Proposed; source-reviewed
:Layer: HAL / interface
:Contract: :ref:`motor-interface-contract`
:Requirements: :ref:`motor-interface-requirements`

Architecture
------------

The MotorDriver view decouples functionality from hardware selection.
It follows Littlebot Pattern B (C object-oriented emulation), whereas
the current TM4C123 typed Motor backend follows Pattern A. The adapter
bridges those patterns without exposing hardware to control clients.

.. code-block:: text

    Functionality / wheel controller
                  |
          MotorDriver public API
                  |
          MotorDriverOps + context
             /              \
       TM4C123 adapter     host mock
              |
       typed MotorTm4c123
        |       |       |
       PWM     GPIO   Encoder

The generic interface owns no hardware or configuration. The composition
root selects/initializes concrete dependencies and manages lifetime,
serialized access, time, scheduling, independent inhibit and reversal.
The backend owns actuation and feedback policy. The functionality owns
the control law and interpretation of valid samples. The Motor interface
does not depend on the concrete driver, an Encoder type or FreeRTOS.

Files
-----

.. list-table::
   :header-rows: 1

   * - File
     - Responsibility
   * - ``include/littlebot_hal/interface/motor_driver.h``
     - Portable types, status enum, feedback sample, operations table and API.
   * - ``src/littlebot_hal/interface/motor_driver.c``
     - Binding validation, command/hint validation, dispatch and output commit.
   * - Concrete backend adapter
     - Static table, typed callback forwarding and translation.
   * - ``tests/unit/test_motor_driver_interface.c``
     - Independent mock-context tests of portable behavior.

Object model and flow
---------------------

MotorDriver contains two pointers: an immutable complete ops table and a
borrowed context. The generic layer never interprets context. An unbound
view contains two NULL pointers; Bind changes both on success, Unbind
clears both. Rejected operations do not change the binding. There is no
initialized/faulted flag in the view; a bound view can refer to a faulted
backend and will propagate the backend rejection. The root must prevent
use after the backend lifetime ends.

Each operation first validates its public operation-specific arguments,
then CheckBinding verifies the entire ops table and context. On success,
dispatch exactly once. SetEffort and SetDirectionHint pass validated inputs;
Stop delegates directly. GetEffort and Sample initialize local temporary
objects, pass their addresses to the callback and copy to caller output
only on OK. The generic layer propagates status unchanged. This design
prevents a backend error from publishing a partial output but cannot
roll back a hardware side effect.

.. code-block:: text

    Validate operation arguments
               |
    Validate view and full operations table
               |
    Dispatch one callback with context
               |
    For output operations: copy only if status OK
               |
    Return callback status

The interface does not examine timestamps or calculate feedback values;
the backend returns relative wheel position and net-average velocity with
direction-source provenance. The root handles clock, freshness and
feedback acquisition deadlines. No heap allocation, internal locking,
hardware-specific retry or reactivation is added.

Integration sequence
--------------------

#. Root independently inhibits actuation and initializes hardware dependencies
   with approved configuration. Initialize the typed backend.
#. Construct a zero-initialized portable view and call the concrete binder
   (see :ref:`motor-contract-adapter`). Check result before use.
#. Supply the view to a functionality; only use MotorDriver operations
   under the root's serialization policy. Acquire feedback with a timestamp
   immediately before the serialized call and enforce actual freshness.
#. Evaluate statuses; handle unsafe or fatal conditions through independent
   protection and backend-specific recovery. Do not treat unbinding as Stop.
#. Quiesce view users, independently inhibit actuation as appropriate, unbind
   and perform controlled backend Deinit. Release dependencies only when
   no longer borrowed. Rebind only to an operational backend.

Two views with distinct contexts may share the same immutable operations
table. The generic code cannot enforce physical ownership or prohibit
aliasing the same backend, so the root coordinates access and ownership.

Verification and source alignment
---------------------------------

Source inspection on branch refactoring_oop_emulation found the portable
API, complete-table checks, two-pointer lifecycle, validation precedence,
unchanged status propagation and temporary outputs already implemented.
The existing host tests exercise binding, independent dispatch, invalid
arguments, output preservation and incomplete tables. Not all cases or
coverage are established by inspecting the test source. No tests were
executed for this documentation update.

The generic Makefile targets test-motor-driver and coverage-motor-driver
exist. The current coverage target advertises 85 percent; do not equate
this with the v0.3 direct-driver 100 percent baseline or prescribe a new
acceptance threshold without approval. See
:ref:`motor-interface-verification-plan`.
