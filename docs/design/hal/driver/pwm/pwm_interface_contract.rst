.. _pwm_driver_contract:

PWM Driver Interface Contract
=============================

:Status: Proposed baseline; pending review and hardware verification
:Source: PWM Driver Contract v0.1 (documentation redistribution)

This document defines externally observable behavior. Normative requirement
statements are maintained in :ref:`pwm_requirements`; proposed C declarations
are in :ref:`pwm_api`. The interface applies to the shared TM4C123 driver,
not to a platform-independent PWM abstraction.

Public data model
-----------------

The following semantics apply to the proposed declarations. Internal state fields are implementation
details, even when exposed to permit caller-allocated storage.

The channel enumeration values are logical indices, not TivaWare output
identifiers or output masks. The count sentinel is not a valid channel.
The implementation may maintain additional private state, including a
resource owner pointer and endpoint handling state.

The instance is caller allocated. Storage and lifetime obligations are
specified by :ref:`PWM-GEN-006 <pwm-gen-006>`. Output/configuration pointer obligations
are specified by :ref:`PWM-VAL-006 <pwm-val-006>`.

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

Duty and channel semantics
--------------------------

The normative command range, validation, readback, endpoints, quantization
and update timing are defined by :ref:`PWM-DUTY-001 <pwm-duty-001>`, :ref:`PWM-DUTY-002 <pwm-duty-002>`, :ref:`PWM-DUTY-003 <pwm-duty-003>`, :ref:`PWM-DUTY-004 <pwm-duty-004>`, :ref:`PWM-DUTY-005 <pwm-duty-005>`, :ref:`PWM-DUTY-006 <pwm-duty-006>`, :ref:`PWM-DUTY-007 <pwm-duty-007>`, :ref:`PWM-DUTY-008 <pwm-duty-008>`.
Channel independence, enable/disable idempotence and inactive-output
behavior are defined by :ref:`PWM-CH-001 <pwm-ch-001>`, :ref:`PWM-CH-002 <pwm-ch-002>`, :ref:`PWM-CH-003 <pwm-ch-003>`, :ref:`PWM-CH-004 <pwm-ch-004>`, :ref:`PWM-CH-005 <pwm-ch-005>`.

Glitch-free transitions are not guaranteed by this draft beyond the
initialization and disabled-output requirements. Transition behavior must
be characterized before motor integration.

Validation and status
---------------------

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

Caller obligations
------------------

Ownership, serialization, ISR restrictions and lifecycle constraints are
specified in :ref:`pwm_requirements` and integrated at system level in
:ref:`pwm_firmware_integration`. A detectable failure preventing safe shutdown
returns IO and retains ownership; the system fault policy applies.

This specification does not establish physical safety or waveform correctness;
see :ref:`pwm_verification_plan`.
