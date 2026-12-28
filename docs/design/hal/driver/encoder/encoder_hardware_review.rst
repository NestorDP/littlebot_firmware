.. _encoder-hardware-review:

Encoder Hardware Configuration Review
=====================================

:Document ID: LBF-ENC-HW-001
:Revision: 0.1
:Date: 2026-12-21
:Status: Source-level review completed; as-built configuration not approved
:Target: TM4C123GH6PM / TivaWare 2.2.0.295
:Related: :ref:`encoder-driver-contract`, :ref:`encoder-baseline-review`

1. Scope and review baseline
----------------------------

The objective is to establish the electrical and peripheral configuration
needed to replace the legacy Encoder with ``encoder_tm4c123_tivaware``,
before integrating it into Motor. The reviewed firmware is
``NestorDP/littlebot_firmware``, branch ``refactoring_oop_emulation``,
commit ``8c32c6b17abd459920f53b4f0dc92bbe5a06dbaf``. All firmware observations
below refer to this commit, not an uncommitted working tree.

.. list-table:: Reviewed sources
   :header-rows: 1
   :widths: 55 45

   * - Path / source
     - Blob / version
   * - ``src/littlebot_hal/hardware_driver/encoder.c``
     - ae66569a9326c42fbae637d157aa31a7fde840ae
   * - ``include/littlebot_hal/hardware_driver/encoder.h``
     - e44fbebb33683675fc6fc1c48faf53619c77d7f1
   * - ``src/main.c``
     - 3587daae553ba2f95a43db3319f432e3a3825867
   * - ``src/task_motor_controller.c``
     - dade3f1cd7044dfb8d47e45f65b0b9fa772495e7
   * - ``src/littlebot_hal/hardware_driver/motor_tm4c123_tivaware.c``
     - f05174ea45a088d578306af68394773c8681ffd9
   * - ``src/littlebot_hal/hardware_driver/pwm_tm4c123_tivaware.c``
     - b04e9173dc4237d5d7dc2257054e4693415391f5
   * - littlebot_hardware/main: ``littlebot/littlebot.kicad_sch``
     - 184d8e948ff42f54b6060fb1146e53e3b9d34c3f
   * - littlebot_workspace/main: ``docs/system/requirements.rst``
     - 6b86f8e4fcf22554baeff79b98cf21cb0c9d66cb
   * - TI TM4C123GH6PM data sheet, Rev. E
     - SPMS376E, sections 10, 21 and pin multiplexing/electrical tables [TI1]_
   * - TI EK-TM4C123GXL user guide
     - SPMU296, board schematic [TI2]_

The hardware repository README explicitly describes an unfinished design.
The inspected KiCad schematic contains generic connector symbols, no wire
or net label records. Neither a finalized netlist nor an encoder part number
or calibration record was retrieved. Firmware pin names establish intent,
not proof of electrical connectivity. The workspace requirements list
general objectives without stable parent IDs; no approved encoder SRS was
available. No board was powered, probed or inspected.

2. Legacy hardware allocation
-----------------------------

.. list-table:: Source-level allocation (not as-built)
   :header-rows: 1
   :widths: 19 23 23 23 30

   * - Side
     - QEI
     - Phase A / clock input
     - Phase B / direction input
     - Additional legacy GPIO output
   * - RIGHT = 0
     - QEI1 / QEI1_BASE
     - PC5 / PHA1
     - PC6 / PHB1
     - PF4 (HIGH for FORWARD_ENCODER)
   * - LEFT = 1
     - QEI0 / QEI0_BASE
     - PD6 / PHA0
     - PD7 / PHB0
     - PC7 (HIGH for FORWARD_ENCODER)

The QEI pin assignments are supported by the device pin mux table in [TI1]_.
PD7 is an NMI-capable, commit-protected pin. Its GPIO commit permission
must be deliberately enabled for configuration and its protection restored
according to the approved board policy. Preserve unrelated GPIO fields and
never reset or disable a GPIO port shared with another driver.

Legacy flags are ``QEI_CONFIG_CAPTURE_A | QEI_CONFIG_NO_RESET |
QEI_CONFIG_CLOCK_DIR | QEI_CONFIG_NO_SWAP``. In that mode QEI interprets
inputs as clock and direction, not two quadrature phases. PC7 and PF4 are
driven by ``EncoderSetPositionDirection``; a plausible intent is an external
connection to the corresponding phase B input. That connection and the
effect of each logic level on the counter have NOT been demonstrated.

If the board is an EK-TM4C123GXL LaunchPad, PF4 is also wired to SW1 (a
grounding user switch) via R13 [TI2]_. Driving PF4 high with that circuit
connected can cause contention if SW1 is pressed. Confirm board revision
and isolation/reallocation of PF4 before configuring it as an output.
Do not assume the switch is absent, or that the PCB connector layout is
identical to the LaunchPad. Do not apply GPIO output drive to an encoder's
push-pull B output.

3. Resource conflict review
---------------------------

.. list-table:: Pin and peripheral ownership
   :header-rows: 1
   :widths: 25 40 35

   * - Component
     - Source allocation
     - Review
   * - PWM
     - PWM0 GEN1, PB4 (left), PB5 (right)
     - No distinct pin overlap with Encoder.
   * - Motor
     - PD2/PD3 (left), PE2/PE3 (right)
     - GPIO D is shared with left QEI; masked changes only.
   * - Encoder
     - PC5/PC6, PD6/PD7; optional PC7/PF4
     - GPIO C shared internally; QEI0/1 individually owned.
   * - UART / future board peripherals
     - Not fully audited here
     - Check pin-mux register/board allocation before release.
   * - Future RGB LED / switches
     - LaunchPad commonly uses PF1/2/3 for RGB and PF4 for SW1
     - Do not reset GPIO F or drive conflicting switch nets.
   * - QEI index
     - Not used; QEI0 index alternatives include PD3 and PF4
     - No index pin is configured. PD3 is already a Motor direction pin.

4. Signal architecture options
------------------------------

.. list-table:: Alternative hardware profiles
   :header-rows: 1
   :widths: 25 37 38

   * - Profile
     - Configuration
     - Observable motion
   * - C: clock/direction, legacy-compatible candidate
     - Pulse signal at phase A, direction at phase B from approved direction
       GPIO loopback; capture-A, no index reset
     - Pulse counts are measured; sign is inferred from the direction hint.
       Back-driving, slip, coast and wrong direction can invalidate sign.
   * - Q: true quadrature, preferred if A/B sensor exists
     - Sensor A and B at QEI phases; both-edge quadrature capture, no index
       reset; no PC7/PF4 direction output
     - Relative signed displacement determined from phase relationship.
       Not absolute position; not immune to noise or missed transitions.

Select one verified profile per side. The proposed API permits both but
there is no requirement to implement a physically unsupported profile in
the initial increment. Any omitted profile must be declared OUT OF SCOPE
before implementation; the software shall reject unsupported profiles.
No automatic electrical detection or direction-from-effort assertion is
allowed. Profile C cannot prove physical standstill or safe reversal.

5. Counts, clock and acquisition
--------------------------------

The legacy ``PULSES_PER_REVOLUTION = 40`` appears in both angle conversion
and the QEI maximum-position argument. Effective counts per wheel revolution
may differ from optical slots, electrical cycles, edges per cycle, shaft
counts or geared output counts. The value 40 is not confirmed.

The QEI maximum position is inclusive [TI1]_. With 40 the modulus is 41;
reverse from zero wraps to 40, and forward from 40 wraps to zero.
It is not a cumulative wheel-position counter. Propose ``UINT32_MAX`` as
maximum so subtraction can use modulo 2^32, with a bounded sample interval
and signed delta extension. Index reset is disabled. Direction changes do
not reset the position.

At the configured 80 MHz clock in main, the legacy timer setup
``SysCtlClockGet() / 2`` targets 0.5 s intervals (40,000,000 clock ticks).
Current controller task delay is 150 ms; its actual controller calls are
commented out. A 0.5 s capture is not necessarily fresh for each control
iteration. For the first refactored design, propose sampling the hardware
position count against actual monotonic elapsed time, avoiding an
independent ISR/timer window. This is a design change, not an observed
existing behavior; review controller resolution and latency before adoption.
If the hardware timer is retained instead, revise the contract and verification
plan to specify reload, prescale, sample freshness, sign, and ISR synchronization.

For illustration only, if 40 effective counts really correspond to a
wheel revolution, one count is approximately 0.15708 rad; at 150 ms it
represents approximately 1.0472 rad/s of average angular velocity.
At 500 ms it represents approximately 0.31416 rad/s. Shorter windows
improve latency but worsen low-speed quantization. The controller may
later filter or use a separate period-based estimator; do not hide this
trade-off inside an undocumented driver filter.

6. Mandatory hardware confirmation checklist
--------------------------------------------

.. list-table:: Release inputs
   :header-rows: 1
   :widths: 13 47 40

   * - ID
     - Verification action / evidence
     - Current state
   * - HW-01
     - Record board revision, encoder part numbers, datasheets, supply
       and ground connections; identify sensor/pulse type per side.
     - OPEN; source cannot establish these values.
   * - HW-02
     - With power removed, verify continuity of each phase and any
       direction loopback; check PF4/SW1 isolation and PD7 NMI policy.
     - OPEN; no powered drive until resolved.
   * - HW-03
     - Review MCU electrical limits, encoder output type and level
       shifting/pull resistors; measure levels and pulse timing in a
       current-limited, independently motor-inhibited bench setup.
     - OPEN; check recommended operating and absolute maximum ratings.
   * - HW-04
     - Capture waveforms in forward/reverse and measure effective count
       change over multiple known wheel revolutions in both directions.
     - OPEN; record counts/rev and sign convention per side.
   * - HW-05
     - Establish physical maximum edge rate including overspeed,
       acceleration, signal noise and timing uncertainty; approve QEI
       capture/filter configuration and min/max sample intervals.
     - OPEN; no assumed performance certification.
   * - HW-06
     - Obtain a complete pin/peripheral allocation and check that
       GPIO C/D/F ownership, index alternatives and button/LED uses
       do not conflict; approve reset/deinit pin disposition.
     - OPEN; source partial allocation reviewed.
   * - HW-07
     - Approve reversal/standstill policy and direction quality
       required by odometry and controller; validate conditions for
       Profile C or select measured quadrature.
     - OPEN; motor coast does not prove standstill.
   * - HW-08
     - Record monotonic time source, resolution, acquisition jitter,
       scheduling max gap and CPU clock policy; validate on target.
     - OPEN; legacy 80 MHz and 150 ms are not approved timing limits.

Use a logic analyzer and an independently measured wheel angle/rate.
Start with artificial signals and motor power isolated; powered runs
are contingent on the Motor physical safety gates. Record actual measured
values and equipment/board/firmware revisions in the verification report.
An incomplete wiring review is not an acceptable substitute for a bench test.

References
----------

.. [TI1] Texas Instruments, TM4C123GH6PM Microcontroller Data Sheet,
   SPMS376E (Rev. E), sections 10 and 21, especially QEI signals and
   functional description. https://www.ti.com/lit/ds/symlink/tm4c123gh6pm.pdf

.. [TI2] Texas Instruments, Tiva C Series TM4C123G LaunchPad Evaluation
   Kit User's Manual, SPMU296, schematic sheet showing SW1/R13.
   https://www.ti.com/lit/ug/spmu296/spmu296.pdf

Other inputs: TivaWare Driver Library documentation and installed
``driverlib/qei.h``, ``driverlib/gpio.h`` for the exact 2.2.0.295 API;
confirm selected calls and any silicon errata against the installed SDK
before implementation.
