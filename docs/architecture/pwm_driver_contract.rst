.. _pwm_driver_contract:

PWM Driver Contract
===================

.. list-table::
   :header-rows: 1
   :widths: 15 25 60
  
   * - Version
     - Date
     - Description
   * - 0.1
     - Initial revision
     - Initial PWM driver contract.
   * - 0.2
     - 2026-12-13
     - Extended the period, frequency and duty-cycle
       numerical models. Established analytical reference
       values and quantization error bounds as part of
       RV-PWM-004.

Purpose and scope
-----------------

This contract defines the behavior of the shared TM4C123 PWM driver used by
both motor drivers. It specifies observable behavior rather than prescribing
register-level implementation details. The driver provides PWM generation,
channel configuration and lifecycle management. Motor direction, effort
mapping, braking, velocity control, encoder acquisition and RTOS scheduling
are outside its scope.

The terms SHALL, SHOULD and MAY denote mandatory requirements,
recommendations and permissions, respectively. Requirement identifiers are
stable within this contract. Compliance requires verification evidence;
this document alone does not establish MISRA compliance.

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
     - PWM_OUT_2, PB4, left motor allocation
   * - Channel 3
     - PWM_OUT_3, PB5, right motor allocation
   * - Period
     - Configured at initialization; nominal legacy value 25000 ticks
   * - Polarity
     - Active high at the PWM pin (proposed; verify on target)

The motor allocations are system-level wiring information, not driver
semantics. The period is expressed in PWM clock ticks, consistent with
the TivaWare period API for up/down counting mode.

The supported period range, granularity and conversion to physical time
are defined in the numerical model presented in this contract.

The nominal legacy period of 25000 ticks is a configuration reference,
not a verified physical frequency. The actual frequency depends on the
system clock and PWM clock divider and shall be confirmed on target.

Architecture and ownership
--------------------------

::

    Motor (left)  -----> shared PwmTm4c123 -----> PWM_OUT_2
    Motor (right) ----->        |          -----> PWM_OUT_3
                                |
                           PWM0 / GEN1

The system composition root owns the driver storage and lifecycle. Motor
instances borrow its address and their assigned channel. They do not own
shared initialization or deinitialization. The driver owns the generator
and its two outputs; board initialization coordinates the global PWM clock
and any other users of GPIOB or PWM0.

General requirements
--------------------

* **PWM-GEN-001:** The driver SHALL use an explicit typed instance pointer.
* **PWM-GEN-002:** The driver SHALL NOT allocate dynamic memory.
* **PWM-GEN-003:** The driver SHALL NOT depend on FreeRTOS.
* **PWM-GEN-004:** The driver SHALL NOT implement motor-specific behavior.
* **PWM-GEN-005:** Public declarations SHALL NOT require TivaWare headers.
* **PWM-GEN-006:** The caller SHALL provide zero-initialized instance storage
  before its first initialization and preserve its address and lifetime
  until successful deinitialization. Active instances SHALL NOT be copied,
  moved, externally modified or reset.
* **PWM-OWN-001:** At most one instance SHALL own PWM0/GEN1 at a time.
* **PWM-OWN-002:** Initialization of a different instance while the resource
  is owned SHALL return BUSY without modifying the owner or hardware.
* **PWM-OWN-003:** Only the composition root SHALL initialize or deinitialize
  the shared instance. Each motor SHALL use only its allocated channel.
* **PWM-OWN-004:** The system SHALL coordinate global clock and peripheral
  ownership. The driver SHALL NOT reset or gate resources used by unrelated
  peripherals or generators.
* **PWM-OWN-005:** External code SHALL NOT reconfigure the owned generator,
  outputs or pin multiplexing during the active lifecycle.

Public data model
-----------------

The following declarations establish the proposed public API. Internal
state fields are implementation details, even when exposed to permit
caller-allocated storage.

.. code-block:: c

    typedef enum {
        PWM_TM4C123_OK = 0,
        PWM_TM4C123_ERROR_INVALID_ARGUMENT,
        PWM_TM4C123_ERROR_NOT_INITIALIZED,
        PWM_TM4C123_ERROR_ALREADY_INITIALIZED,
        PWM_TM4C123_ERROR_IO,
        PWM_TM4C123_ERROR_BUSY
    } PwmTm4c123Status;

    typedef enum {
        PWM_TM4C123_CHANNEL_2 = 0,
        PWM_TM4C123_CHANNEL_3,
        PWM_TM4C123_CHANNEL_COUNT
    } PwmTm4c123Channel;

    typedef struct {
        uint32_t period_ticks;
    } PwmTm4c123Config;

    typedef struct {
        PwmTm4c123Config config;
        float duty_cycle[PWM_TM4C123_CHANNEL_COUNT];
        bool channel_enabled[PWM_TM4C123_CHANNEL_COUNT];
        bool initialized;
    } PwmTm4c123;

The channel enumeration values are logical indices, not TivaWare output
identifiers or output masks. The count sentinel is not a valid channel.
The implementation may maintain additional private state, including a
resource owner pointer and endpoint handling state.

.. code-block:: c

    PwmTm4c123Status PwmTm4c123_Init(
        PwmTm4c123 *self, const PwmTm4c123Config *config);

    PwmTm4c123Status PwmTm4c123_SetDutyCycle(
        PwmTm4c123 *self, PwmTm4c123Channel channel, float duty_cycle);

    PwmTm4c123Status PwmTm4c123_GetDutyCycle(
        const PwmTm4c123 *self, PwmTm4c123Channel channel,
        float *duty_cycle);

    PwmTm4c123Status PwmTm4c123_EnableChannel(
        PwmTm4c123 *self, PwmTm4c123Channel channel);

    PwmTm4c123Status PwmTm4c123_DisableChannel(
        PwmTm4c123 *self, PwmTm4c123Channel channel);

    PwmTm4c123Status PwmTm4c123_Deinit(PwmTm4c123 *self);

Lifecycle
---------

The instance has two normal lifecycle states: uninitialized (U) and
initialized (I). A hardware fault that prevents safe rollback is outside
the normal lifecycle and requires system-level fault handling; normal
operation shall not resume until safety is established.

.. list-table:: State-operation matrix (valid arguments)
   :header-rows: 1
   :widths: 30 35 35

   * - Operation
     - U
     - I
   * - Init
     - OK -> I; failure -> U
     - ALREADY_INITIALIZED -> I
   * - SetDutyCycle
     - NOT_INITIALIZED -> U
     - OK -> I
   * - GetDutyCycle
     - NOT_INITIALIZED -> U
     - OK -> I
   * - EnableChannel
     - NOT_INITIALIZED -> U
     - OK -> I
   * - DisableChannel
     - NOT_INITIALIZED -> U
     - OK -> I
   * - Deinit
     - NOT_INITIALIZED -> U
     - OK -> U

For Init, BUSY is possible in U when another instance owns the hardware.
The table describes normal transitions, not recovery from hardware faults.
Each channel independently has a logical enabled flag and stored duty
command. Logical enable does not imply that the physical output is
switching: a zero-duty enabled channel is inactive at the pin.

Initialization and configuration
--------------------------------

* **PWM-INIT-001:** Init SHALL configure shared resources once per successful
  lifecycle and copy the supplied configuration into the instance.
* **PWM-INIT-002:** Successful Init SHALL establish both channels disabled,
  both stored duty commands zero, and the instance initialized.
* **PWM-INIT-003:** Init failure SHALL leave the instance uninitialized and
  release any ownership acquired by that call, provided safe rollback is
  possible. It SHALL NOT disturb an existing owner.
* **PWM-INIT-004:** Peripheral readiness waits SHALL have a finite bound;
  readiness timeout SHALL return IO.
* **PWM-INIT-005:** Initialization SHALL avoid unintended active pulses
  during pin mux, generator and output configuration.
* **PWM-CFG-001:** Both channels SHALL share the configured period.
* **PWM-CFG-002:** The period SHALL be nonzero and representable without
  truncation by the selected hardware mode and TivaWare API. Unsupported
  periods SHALL be rejected before hardware changes.
* **PWM-CFG-003:** The period, counting mode and clock divider SHALL NOT be
  changed during the initialized lifecycle.

Supported period range
~~~~~~~~~~~~~~~~~~~~~~

The PWM generator operates in up/down counting mode using a
16-bit load register. The counter traverses the interval from
zero to the configured load value and then returns to zero.

Let :math:`P` denote the configured PWM period in clock ticks
and :math:`L` denote the value of the generator load register.

The relationship between the configured period and the load
register is:

.. math::

   P = 2L

Consequently:

.. math::

   L = \frac{P}{2}

Since the load register is 16 bits wide, its maximum
representable value is:

.. math::

   L_{\max} = 2^{16} - 1 = 65535

The maximum representable period in up/down counting mode is:

.. math::

   P_{\max} = 2(2^{16} - 1) = 131070

The minimum supported period is four ticks, corresponding to
a load value of two. This ensures that at least one interior
duty-cycle value is representable.

The supported period shall satisfy:

.. math::

   4 \leq P \leq 131070

and:

.. math::

   P \bmod 2 = 0

Therefore, the set of supported periods is:

.. math::

   P \in \{4, 6, 8, \ldots, 131068, 131070\}

Odd periods and periods outside the supported range SHALL
be rejected before any hardware configuration is performed,
in accordance with PWM-CFG-002.

This range describes numerical representability by the
selected PWM configuration. It does not establish the
operating frequency limits of the external motor driver.

PWM frequency and period
~~~~~~~~~~~~~~~~~~~~~~~~

Let :math:`f_{\mathrm{SYSCLK}}` denote the system clock
frequency and :math:`N_{\mathrm{DIV}}` denote the configured
PWM clock division factor.

The PWM clock frequency is:

.. math::

   f_{\mathrm{PWMCLK}} =
   \frac{f_{\mathrm{SYSCLK}}}{N_{\mathrm{DIV}}}

The duration of one PWM clock tick is:

.. math::

   T_{\mathrm{tick}} =
   \frac{1}{f_{\mathrm{PWMCLK}}}

The physical PWM period is:

.. math::

   T_{\mathrm{PWM}} =
   P T_{\mathrm{tick}} =
   \frac{P}{f_{\mathrm{PWMCLK}}}

The corresponding PWM frequency is:

.. math::

   f_{\mathrm{PWM}} =
   \frac{1}{T_{\mathrm{PWM}}} =
   \frac{f_{\mathrm{PWMCLK}}}{P}

Substituting the PWM clock expression:

.. math::

   f_{\mathrm{PWM}} =
   \frac{f_{\mathrm{SYSCLK}}}
        {N_{\mathrm{DIV}} P}

The current hardware allocation specifies a PWM clock
division factor of one.

Both channels SHALL operate at the same PWM frequency,
in accordance with PWM-CFG-001.

The actual PWM frequency depends on the system clock
configuration established by the system composition root
or board initialization layer.

Physical frequency and period SHALL be verified on target.

Duty cycle and output semantics
-------------------------------

* **PWM-DUTY-001:** Duty commands SHALL be finite normalized floats in the
  inclusive interval [0.0, 1.0].
* **PWM-DUTY-002:** NaN, infinity and out-of-range values SHALL be rejected
  with INVALID_ARGUMENT, without changing state or hardware.
* **PWM-DUTY-003:** Updating one channel SHALL NOT change the other
  channel's command, enable state or steady-state waveform.
* **PWM-DUTY-004:** A successful SetDutyCycle SHALL store the accepted
  command. A disabled channel SHALL remain physically inactive.
* **PWM-DUTY-005:** GetDutyCycle SHALL return the last accepted command,
  including when the channel is disabled; it SHALL NOT claim measured duty.
* **PWM-DUTY-006:** When logically enabled, zero duty SHALL produce a
  continuously inactive output and unity duty SHALL produce a continuously
  active output. Endpoint implementation SHALL be verified on target.
* **PWM-DUTY-007:** Interior commands SHALL be mapped to the nearest
  realizable duty (ties toward the larger duty), using the actual hardware
  granularity. The steady-state quantization error SHALL not exceed half
  the spacing between adjacent realizable duties.
* **PWM-DUTY-008:** Updates SHALL take effect by the end of the next complete
  PWM period after successful return, unless a documented hardware limit
  requires revising this requirement before baseline approval.

The ideal active duration is D times the physical period. The actual
conversion to compare values must account for up/down counting and
TivaWare API semantics. Endpoint handling may require a distinct hardware
mechanism; it must not stop the shared generator or affect the other output.
Glitch-free transitions are not guaranteed by this draft beyond the
initialization and disabled-output requirements. Transition behavior must
be characterized before motor integration.

Numerical model
~~~~~~~~~~~~~~~

Let :math:`D` denote the accepted normalized duty-cycle
command, represented by the public API as a finite
floating-point value satisfying:

.. math::

   0 \leq D \leq 1

Let :math:`W_{\mathrm{ideal}}` denote the ideal active pulse
width expressed in PWM clock ticks.

The ideal pulse width is:

.. math::

   W_{\mathrm{ideal}} = PD

The corresponding ideal active duration is:

.. math::

   T_{\mathrm{active,ideal}} =
   D T_{\mathrm{PWM}}

Due to the discrete counter representation and the selected
up/down counting mode, not every ideal pulse width is
directly representable.

The driver SHALL map the accepted command to the nearest
realizable duty-cycle value, in accordance with PWM-DUTY-007.

The numerical model describes steady-state output behavior
for a logically enabled channel under normal hardware
operating conditions.

Duty-cycle quantization
~~~~~~~~~~~~~~~~~~~~~~~

In up/down counting mode, the realizable pulse widths are
quantized in increments of two PWM clock ticks.

The set of realizable pulse widths is:

.. math::

   W \in \{0, 2, 4, \ldots, P-2, P\}

Let :math:`Q` denote the quantized half-width.

The quantized half-width is calculated as:

.. math::

   Q = \left\lfloor \frac{P}{2}D + \frac{1}{2}
       \right\rfloor

Equivalently, using the generator load value:

.. math::

   Q = \left\lfloor LD + \frac{1}{2} \right\rfloor

The realizable pulse width is:

.. math::

   W = 2Q

The quantized duty cycle is therefore:

.. math::

   D_q = \frac{W}{P} = \frac{Q}{L}

The rounding operation SHALL select the nearest realizable
pulse width. When the ideal value lies exactly halfway
between two realizable values, the larger value SHALL
be selected.

The reference value of :math:`D` is the numerical value of
the accepted floating-point command, rather than an ideal
decimal representation of the caller's original input.

The implementation may select any arithmetic representation
that satisfies this numerical model and the quantization
requirements.

Comparator value
~~~~~~~~~~~~~~~~

For an interior quantized pulse width:

.. math::

   0 < W < P

the comparator value is determined by the selected
up/down counting mode and the center-aligned waveform.

Let :math:`C` denote the comparator register value.

The comparator value is:

.. math::

   C = L - \frac{W}{2}

Substituting the quantized half-width:

.. math::

   C = L - Q

For interior pulse widths, the comparator value satisfies:

.. math::

   1 \leq C \leq L-1

The generator output becomes active at the comparator
match during up-counting and becomes inactive at the
comparator match during down-counting.

Channel 2 uses comparator A, while channel 3 uses
comparator B.

Both comparators share the same counter and load value,
but SHALL be independently configurable.

Zero and full-duty endpoints are excluded from this
comparator-based model and require distinct output
handling.

Quantization resolution and error
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The spacing between adjacent realizable pulse widths is:

.. math::

   \Delta W = 2

The corresponding duty-cycle resolution is:

.. math::

   \Delta D = \frac{2}{P} = \frac{1}{L}

The number of distinct realizable duty-cycle levels,
including zero and unity, is:

.. math::

   N_{\mathrm{levels}} = L + 1 = \frac{P}{2} + 1

The signed steady-state quantization error is:

.. math::

   e_D = D_q - D

The absolute quantization error is:

.. math::

   |e_D| = |D_q - D|

Since the quantization operation selects the nearest
realizable value, the maximum absolute error is half
the spacing between adjacent duty-cycle levels.

Therefore:

.. math::

   |e_D| \leq \frac{\Delta D}{2}

Substituting the duty-cycle resolution:

.. math::

   |e_D| \leq \frac{1}{P}

The corresponding maximum pulse-width quantization
error is:

.. math::

   |W - W_{\mathrm{ideal}}| \leq 1

expressed in PWM clock ticks.

The maximum active-duration quantization error is:

.. math::

   |T_{\mathrm{active}} -
     T_{\mathrm{active,ideal}}|
   \leq T_{\mathrm{tick}}

These bounds apply to steady-state numerical quantization.
They do not include clock uncertainty, electrical
propagation delays, measurement uncertainty or transient
waveform behavior.

The implementation SHALL satisfy these bounds in
accordance with PWM-DUTY-007.

Endpoint handling
~~~~~~~~~~~~~~~~~

The quantized pulse width determines the output operating
mode.

.. math::

   \mathrm{Mode}(W) =
   \begin{cases}
       \mathrm{Inactive}, & W = 0 \\
       \mathrm{PWM},      & 0 < W < P \\
       \mathrm{Active},   & W = P
   \end{cases}

The zero-duty quantization region is:

.. math::

   0 \leq D < \frac{1}{P}

The interior duty-cycle region is:

.. math::

   \frac{1}{P} \leq D < 1 - \frac{1}{P}

The full-duty quantization region is:

.. math::

   1 - \frac{1}{P} \leq D \leq 1

These thresholds are mathematical boundaries evaluated
using the numerical value of the accepted floating-point
command.

For a logically enabled channel:

* A quantized pulse width of zero SHALL produce a
  continuously inactive steady-state output.
* An interior pulse width SHALL produce a periodic
  center-aligned PWM waveform.
* A quantized pulse width equal to the configured period
  SHALL produce a continuously active steady-state output.

A logically disabled channel SHALL remain physically
inactive regardless of its stored duty command.

Endpoint handling SHALL NOT stop the shared generator
or modify the other channel's configuration.

The electrical behavior of both endpoints and transitions
between operating modes SHALL be verified on target.

Numerical reference example
~~~~~~~~~~~~~~~~~~~~~~~~~~~

Consider the nominal configuration:

.. list-table:: Reference configuration
   :header-rows: 1
   :widths: 60 40

   * - Parameter
     - Value
   * - System clock frequency
     - 80 MHz
   * - PWM clock divider
     - 1
   * - PWM period
     - 25000 ticks
   * - Load register
     - 12500
   * - PWM frequency
     - 3200 Hz
   * - Physical PWM period
     - 312.5 us
   * - PWM clock tick duration
     - 12.5 ns
   * - Duty-cycle resolution
     - 0.008 %
   * - Maximum quantization error
     - 0.004 percentage points
   * - Number of realizable duty levels
     - 12501

For this configuration, the following numerical results
are expected:

.. list-table:: Reference duty-cycle values
   :header-rows: 1
   :widths: 20 20 20 20 20

   * - Duty command
     - Half-width
     - Pulse width
     - Comparator
     - Active time
   * - 0.00
     - 0
     - 0
     - N/A
     - 0 us
   * - 0.25
     - 3125
     - 6250
     - 9375
     - 78.125 us
   * - 0.50
     - 6250
     - 12500
     - 6250
     - 156.250 us
   * - 0.75
     - 9375
     - 18750
     - 3125
     - 234.375 us
   * - 1.00
     - 12500
     - 25000
     - N/A
     - 312.500 us

The comparator value is not applicable to endpoint
operation.

These values are analytical reference results for
verification activities. They do not constitute measured
hardware results.

Channel management
------------------

* **PWM-CH-001:** Each channel SHALL be independently enabled and disabled.
* **PWM-CH-002:** Disabling one channel SHALL NOT interrupt the other channel
  or stop the shared generator.
* **PWM-CH-003:** Enable and Disable SHALL be idempotent and return OK when
  the requested logical state is already established.
* **PWM-CH-004:** Disable SHALL preserve the stored duty command and make
  the physical output inactive. Enable SHALL apply the stored command.
* **PWM-CH-005:** The disabled output SHALL remain inactive regardless of
  stored duty. Inactive means low for the proposed active-high configuration;
  electrical behavior shall be confirmed on target.

Validation and error handling
-----------------------------

* **PWM-VAL-001:** All operations SHALL reject null instance pointers.
* **PWM-VAL-002:** Channel operations SHALL reject invalid channel values
  before indexing arrays or accessing hardware.
* **PWM-VAL-003:** All operations except Init SHALL require an initialized
  instance.
* **PWM-VAL-004:** Init SHALL reject null configuration pointers; GetDutyCycle
  SHALL reject null output pointers.
* **PWM-VAL-005:** Argument validation failures SHALL NOT modify hardware,
  instance state or caller output storage.
* **PWM-VAL-006:** GetDutyCycle SHALL write its output only on success.
  Caller-provided output storage SHALL be writable and shall not overlap
  driver state. Configuration storage SHALL be readable during Init and
  shall not overlap the instance.
* **PWM-ERR-001:** Detectable hardware initialization failures SHALL return
  IO. TivaWare void-returning operations SHALL NOT be treated as proof of
  physical signal correctness.
* **PWM-ERR-002:** If safe rollback cannot be established, the system SHALL
  inhibit motor actuation and require fault recovery before further use.
  The mechanism is a system integration obligation, not an implicit
  guarantee of the PWM API.

Validation precedence is deterministic: check null pointers, then channel
and scalar argument validity (including period or duty), then lifecycle
state, then ownership for Init, then perform hardware operations. Invalid
arguments therefore take precedence over lifecycle errors. Arbitrary
invalid non-null pointers are outside the supported C calling contract.

.. list-table:: Status meanings
   :header-rows: 1
   :widths: 35 65

   * - Status suffix
     - Meaning
   * - OK
     - Requested operation completed under the contract.
   * - ERROR_INVALID_ARGUMENT
     - Null pointer, invalid channel, unsupported period or invalid duty.
   * - ERROR_NOT_INITIALIZED
     - Operation requires an active instance.
   * - ERROR_ALREADY_INITIALIZED
     - Init called on the active instance.
   * - ERROR_IO
     - Detectable hardware operation failure.
   * - ERROR_BUSY
     - Another instance owns the fixed hardware.

Deinitialization
----------------

* **PWM-DEINIT-001:** Deinit SHALL disable both outputs before stopping the
  owned generator.
* **PWM-DEINIT-002:** Successful Deinit SHALL clear initialized state,
  channel enable flags and stored commands, and release ownership.
* **PWM-DEINIT-003:** Deinit SHALL NOT disable unrelated peripheral clocks
  or alter unrelated PWM outputs or GPIO pins.
* **PWM-DEINIT-004:** After successful Deinit the instance SHALL be eligible
  for reinitialization. Outputs SHALL remain inactive until explicit enable.

Deinit is a system lifecycle operation, not a per-motor stop operation.
The caller shall quiesce all users first. If a detectable failure prevents
safe shutdown, return IO, retain ownership, and invoke the system fault
policy; successful shutdown shall not be reported. Physical motor safety
also depends on the external motor driver and direction/enable signals.

Concurrency
-----------

* **PWM-CON-001:** The caller SHALL serialize all access to the shared
  instance, including reads and channel operations on different channels.
* **PWM-CON-002:** Init and Deinit SHALL execute with exclusive access to
  the fixed hardware and resource ownership state.
* **PWM-CON-003:** The driver SHALL NOT create RTOS locks, tasks or queues.
* **PWM-CON-004:** The API SHALL NOT be called from an ISR in version 0.1.
* **PWM-CON-005:** The composition root SHALL initialize the shared driver
  before motor tasks access it and quiesce those tasks before Deinit.

The RTOS integration layer may use a shared mutex around complete driver
calls. Separate per-channel locks are insufficient because TivaWare may
perform read-modify-write operations on shared registers. No timing bound
for lock acquisition is provided by this driver.

Operation contracts
-------------------

.. list-table:: Operation summary
   :header-rows: 1
   :widths: 24 38 38

   * - Operation
     - Success postcondition
     - Permitted errors (suffixes)
   * - Init
     - Owns hardware; both channels disabled, duty zero.
     - INVALID_ARGUMENT, ALREADY_INITIALIZED, BUSY, IO
   * - SetDutyCycle
     - Stores command and applies it if enabled; other channel unchanged.
     - INVALID_ARGUMENT, NOT_INITIALIZED
   * - GetDutyCycle
     - Writes stored command; no hardware access required.
     - INVALID_ARGUMENT, NOT_INITIALIZED
   * - EnableChannel
     - Selected channel logically enabled; stored command applied.
     - INVALID_ARGUMENT, NOT_INITIALIZED
   * - DisableChannel
     - Selected output inactive; stored command preserved.
     - INVALID_ARGUMENT, NOT_INITIALIZED
   * - Deinit
     - Both outputs inactive, generator stopped, ownership released.
     - INVALID_ARGUMENT, NOT_INITIALIZED, IO

Channel operations assume accessible, correctly initialized hardware.
If implementation introduces detectable channel-operation failures,
revise the status matrix and define rollback semantics before approval.
No operation may retain caller configuration or output pointers.

Verification requirements
-------------------------

Verification methods: RV = review, UT = host unit test with a TivaWare
substitute where appropriate, IT = target integration test. Host tests
cannot establish physical waveform correctness.

.. list-table:: Initial verification objectives
   :header-rows: 1
   :widths: 18 57 25

   * - ID
     - Objective
     - Requirements
   * - RV-PWM-001
     - Review abstraction, dependencies, storage and ownership.
     - GEN-001..006, OWN-003..005
   * - UT-PWM-001
     - Init success, copied configuration, duplicate Init and second owner.
     - INIT-001..002, OWN-001..002
   * - UT-PWM-002
     - Invalid pointers, channels, period, duty, NaN and infinities; precedence.
     - VAL-001..006, CFG-002, DUTY-001..002
   * - UT-PWM-003
     - Inject readiness timeout; verify rollback and retry.
     - INIT-003..004, ERR-001
   * - UT-PWM-004
     - Verify independent command storage, readback and disabled updates.
     - DUTY-003..005, CH-001..004
   * - UT-PWM-005
     - Verify lifecycle transitions, idempotence, deinit and ownership reuse.
     - CH-003, DEINIT-001..004
   * - IT-PWM-001
     - Measure startup, disabled and shutdown pin states with motor power isolated.
     - INIT-002, INIT-005, CH-005, DEINIT-001..004
   * - IT-PWM-002
     - Measure period and duty at 0, 0.25, 0.5, 0.75, 1 and near endpoints.
     - CFG-001..003, DUTY-006..008
   * - IT-PWM-003
     - Change and disable each channel while the other is operating; measure both.
     - DUTY-003, CH-001..002, CH-004..005
   * - IT-PWM-004
     - Characterize transitions, including endpoints and re-enable with stored duty.
     - DUTY-006..008, CH-003..005
   * - RV-PWM-002
     - Review synchronization, lifecycle ownership and fault recovery integration.
     - CON-001..005, ERR-002, OWN-003..005
   * - IT-PWM-005
     - Exercise serialized access from both motor tasks and controlled shutdown.
     - CON-001..005, CH-002

Requirement references in the table omit the common PWM- prefix. This is
an initial mapping, not a completed verification traceability matrix.
Record the exact source revision, toolchain, TivaWare version, target
configuration, measured results and pass/fail evidence. Waveform tests
shall use an oscilloscope or suitable logic analyzer and account for
instrument uncertainty. Begin with motor power isolated.

Acceptance and open decisions
-----------------------------

Before approving the implementation baseline:

* Confirm the exact supported period range and granularity for the installed
  TivaWare version and selected counting mode.
* Confirm active-high polarity, safe pin state during mux transitions, and
  a feasible independent implementation of both duty endpoints.
* Confirm update latency and transition behavior, revising DUTY-008 if
  necessary before implementation acceptance.
* Select and document a finite readiness timeout and rollback procedure.
* Confirm board-level clock ownership and the external motor inhibit/fault
  recovery mechanism.
* Complete the requirement-level traceability matrix and verification plan.

The contract is accepted only after these decisions are resolved and
reviewed. Implementation acceptance additionally requires successful build,
review, unit and target verification of applicable requirements. No
hardware test or source-code audit is claimed by this draft.

References
----------

* Littlebot C abstraction standard (Pattern A and Pattern B).
* Littlebot motor subsystem architecture and SerialPort contract.
* Texas Instruments TM4C123GH6PM data sheet, PWM chapter.
* TivaWare Peripheral Driver Library User's Guide and installed driverlib
  PWM and system-control source files.

The Texas Instruments references identify documents to consult during
implementation; their version-specific contents have not been verified
for this draft.
