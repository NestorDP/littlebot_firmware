.. _pwm_hardware_configuration:

PWM Peripheral Configuration
============================

:Status: Proposed baseline; pending review and hardware verification
:Source: PWM Driver Contract v0.1 (documentation redistribution)

Hardware allocation
-------------------

.. list-table:: Fixed hardware configuration
   :header-rows: 1
   :widths: 35 65

   * - Resource
     - Allocation
   * - Target
     - TM4C123GH6PM, TivaWare
   * - Peripheral / generator
     - PWM0 / PWM_GEN_1
   * - Clock divider
     - SYSCTL_PWMDIV_1
   * - Counting mode
     - Up/down
   * - Channel 2
     - PWM_OUT_2, PB4
   * - Channel 3
     - PWM_OUT_3, PB5
   * - Period
     - Configured at initialization; nominal legacy value 25000 ticks
   * - Polarity
     - Active high at the PWM pin (proposed; verify on target)

Motor wiring allocation is defined in :ref:`pwm_hardware_allocation`.
The period is expressed in the units accepted by the TivaWare
period API. Its valid range, granularity and conversion to physical time
shall be established from the applicable device and TivaWare documentation
before implementation. The legacy value is not a verified frequency claim.

Open hardware decisions
-----------------------

* Confirm the exact supported period range and granularity for the installed TivaWare version and selected counting mode.
* Confirm active-high polarity and safe pin state during mux transitions; verify independent endpoint behavior.
* Confirm timing and transition behavior on target.

References
----------

* Texas Instruments TM4C123GH6PM data sheet, PWM chapter.
* TivaWare Peripheral Driver Library User's Guide and installed driverlib
  PWM and system-control source files.

The Texas Instruments references identify documents to consult during
implementation; their version-specific contents have not been verified
for this draft.
