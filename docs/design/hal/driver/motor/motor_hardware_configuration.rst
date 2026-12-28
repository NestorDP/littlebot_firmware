.. _motor-hardware-configuration:

Motor Hardware Configuration
============================

:Revision: 0.4 (v0.3 allocation retained; proposed Encoder dependency documented)
:Status: Source-level allocation defined; physical and system acceptance deferred
:Scope: Littlebot firmware motor driver and L298N backend
:Target: TM4C123GH6PM / TivaWare / L298N
:Contract: :ref:`motor-driver-contract`
:Requirements: :ref:`motor-requirements`

Purpose and scope
-----------------

Document the logical hardware allocation of each Motor instance under
the supplied v0.3 contract. This configuration is not an as-built
schematic or verified electrical design. No motor model, supply voltage,
safe current, PWM frequency, dead time or physical orientation is newly
specified. See :ref:`motor-baseline-gates`.

Hardware architecture
---------------------

Each bridge uses its enable input for PWM and two GPIO inputs for direction.
For the TM4C123 backend, the direction pins must be addressable together by a
single masked GPIO write (normally on the same GPIO port). The enable signal
must be controllable by software; any module enable jumper must not override it.

Logical connections (not a physical wiring schematic)::

   Shared PWM driver --> LEFT  enable (CHANNEL_2 / PB4)
                     --> RIGHT enable (CHANNEL_3 / PB5)

   LEFT Motor GPIO   --> LEFT  direction inputs (PD2, PD3)
   RIGHT Motor GPIO  --> RIGHT direction inputs (PE2, PE3)

The composition root manages the shared PWM driver lifecycle. Each
Motor instance controls only its allocated bridge and direction pins.
No physical connector numbers or bridge terminal labels are assumed.

.. _motor-fixed-allocation:

Fixed GPIO and PWM allocation
-----------------------------

.. list-table:: Fixed logical allocation (source-level baseline)
   :header-rows: 1

   * - Side
     - PWM
     - Direction pins
     - Forward/reverse/coast
   * - LEFT
     - CHANNEL_2; PB4
     - PD2, PD3
     - bit 3 HIGH / bit 2 HIGH / both LOW
   * - RIGHT
     - CHANNEL_3; PB5
     - PE2, PE3
     - bit 3 HIGH / bit 2 HIGH / both LOW

Forward and reverse each have the other direction bit LOW. This allocation
is the source-level baseline, not an as-built validation of wheel orientation,
pin mux, jumper, voltage, enable polarity or actual wiring. Target review
shall resolve those details before powered operation.

Direction truth table
---------------------

The following table restates the source-level allocation. The LEFT and
RIGHT columns describe their respective instances, not simultaneous
commands to both motors.

.. list-table:: Logical direction output levels
   :header-rows: 1
   :widths: 24 19 19 19 19

   * - Logical state
     - LEFT PD2
     - LEFT PD3
     - RIGHT PE2
     - RIGHT PE3
   * - Forward
     - LOW
     - HIGH
     - LOW
     - HIGH
   * - Reverse
     - HIGH
     - LOW
     - HIGH
     - LOW
   * - Coast (zero effort)
     - LOW
     - LOW
     - LOW
     - LOW

The bridge enable is controlled by PWM. Transition ordering, accepted
effort and Stop behavior are defined in :ref:`motor-contract-direction`.
A disabled bridge does not guarantee physical wheel standstill.

Resource ownership
------------------

Motor owns its side, allocated PWM channel and direction pins only.
It does not alter shared PWM frequency, stop the shared generator,
disable shared peripheral clocks or modify unowned GPIO. See
:ref:`motor-contract-ownership` for the complete ownership contract.
Both direction bits must support a single masked GPIO write.

Hardware review and acceptance gates
------------------------------------

The checklist below organizes the original P07/P08/P10 obligations;
all items remain open pending physical review or evidence.

.. list-table:: Open target review
   :header-rows: 1
   :widths: 25 52 23

   * - Area
     - Review/evidence
     - Gate
   * - Pin mux and wiring
     - Confirm actual GPIO routing, side assignment and wheel polarity;
       confirm masked direction update.
     - P07/P08
   * - Bridge enable
     - Confirm enable polarity, jumper configuration and independently
       inhibited actuation during startup and controlled recovery.
     - P07/P08
   * - Electrical and clock configuration
     - Confirm actual voltage levels, PWM clock/period and compatible
       L298N frequency. No fixed operating values are assumed.
     - P07/P08
   * - Timing and numerical behavior
     - Establish transient timing, endpoint behavior and measurement
       acceptance criteria for the target.
     - P07/P08
   * - Physical reversal protection
     - Approve reversal/inhibit policy and current characterization.
       No fixed dead time or assurance of rotor standstill is established.
     - P10 / IT-MOTOR-007

Powered operation requires the approved system protection policy and
target evidence. Host verification alone is not physical acceptance.
See :ref:`motor-baseline-gates`.


Encoder dependency (proposed extension)
---------------------------------------

The concrete Motor now borrows a previously initialized Encoder of the same
physical side. Ownership of QEI, phase GPIO, direction-hint GPIO, count
calibration, mode/profile and sampling timing remains in the Encoder driver
and its hardware configuration; do not duplicate these allocations here.
Motor never directly configures QEI or changes Encoder lifecycle. The shared
GPIO port D contains LEFT Motor direction pins and Encoder phase resources;
preserve unowned GPIO and shared clocks. Approve board/profile and sign
calibration in the Encoder configuration before enabling powered operation.

The inspected Encoder implementation defaults both board profile macros
to disabled; host synthetic profiles do not establish an approved target
configuration. No actual Encoder mode, wiring, counts per revolution or
target timing is inferred. The root must review combined Motor/Encoder/PWM
allocation and independently enforce startup inhibit, feedback freshness,
quiet inputs/reversal and failure recovery. See :ref:`motor-contract-feedback`.
