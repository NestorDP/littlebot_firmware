.. _pwm_requirements:

PWM Driver Requirements
=======================

:Status: Proposed baseline; pending review and hardware verification
:Source: PWM Driver Contract v0.1 (documentation redistribution)

The terms SHALL, SHOULD and MAY denote mandatory requirements,
recommendations and permissions, respectively. Requirement identifiers are
stable across the documentation migration. Compliance requires verification
evidence; this document alone does not establish MISRA compliance.

The requirements below retain their original wording and identifiers,
including caller and system obligations. See :ref:`pwm_driver_contract`,
:ref:`pwm_firmware_integration` and :ref:`pwm_verification_plan`.

General requirements
--------------------

.. _pwm-gen-001:

PWM-GEN-001
~~~~~~~~~~~

The driver SHALL use an explicit typed instance pointer.

.. _pwm-gen-002:

PWM-GEN-002
~~~~~~~~~~~

The driver SHALL NOT allocate dynamic memory.

.. _pwm-gen-003:

PWM-GEN-003
~~~~~~~~~~~

The driver SHALL NOT depend on FreeRTOS.

.. _pwm-gen-004:

PWM-GEN-004
~~~~~~~~~~~

The driver SHALL NOT implement motor-specific behavior.

.. _pwm-gen-005:

PWM-GEN-005
~~~~~~~~~~~

Public declarations SHALL NOT require TivaWare headers.

.. _pwm-gen-006:

PWM-GEN-006
~~~~~~~~~~~

The caller SHALL provide zero-initialized instance storage
before its first initialization and preserve its address and lifetime
until successful deinitialization. Active instances SHALL NOT be copied,
moved, externally modified or reset.

Resource ownership
------------------

.. _pwm-own-001:

PWM-OWN-001
~~~~~~~~~~~

At most one instance SHALL own PWM0/GEN1 at a time.

.. _pwm-own-002:

PWM-OWN-002
~~~~~~~~~~~

Initialization of a different instance while the resource
is owned SHALL return BUSY without modifying the owner or hardware.

.. _pwm-own-003:

PWM-OWN-003
~~~~~~~~~~~

Only the composition root SHALL initialize or deinitialize
the shared instance. Each motor SHALL use only its allocated channel.

.. _pwm-own-004:

PWM-OWN-004
~~~~~~~~~~~

The system SHALL coordinate global clock and peripheral
ownership. The driver SHALL NOT reset or gate resources used by unrelated
peripherals or generators.

.. _pwm-own-005:

PWM-OWN-005
~~~~~~~~~~~

External code SHALL NOT reconfigure the owned generator,
outputs or pin multiplexing during the active lifecycle.

Initialization
--------------

.. _pwm-init-001:

PWM-INIT-001
~~~~~~~~~~~~

Init SHALL configure shared resources once per successful
lifecycle and copy the supplied configuration into the instance.

.. _pwm-init-002:

PWM-INIT-002
~~~~~~~~~~~~

Successful Init SHALL establish both channels disabled,
both stored duty commands zero, and the instance initialized.

.. _pwm-init-003:

PWM-INIT-003
~~~~~~~~~~~~

Init failure SHALL leave the instance uninitialized and
release any ownership acquired by that call, provided safe rollback is
possible. It SHALL NOT disturb an existing owner.

.. _pwm-init-004:

PWM-INIT-004
~~~~~~~~~~~~

Peripheral readiness waits SHALL have a finite bound;
readiness timeout SHALL return IO.

.. _pwm-init-005:

PWM-INIT-005
~~~~~~~~~~~~

Initialization SHALL avoid unintended active pulses
during pin mux, generator and output configuration.

Configuration
-------------

.. _pwm-cfg-001:

PWM-CFG-001
~~~~~~~~~~~

Both channels SHALL share the configured period.

.. _pwm-cfg-002:

PWM-CFG-002
~~~~~~~~~~~

The period SHALL be nonzero and representable without
truncation by the selected hardware mode and TivaWare API. Unsupported
periods SHALL be rejected before hardware changes.

.. _pwm-cfg-003:

PWM-CFG-003
~~~~~~~~~~~

The period, counting mode and clock divider SHALL NOT be
changed during the initialized lifecycle.

Duty cycle and output semantics
-------------------------------

.. _pwm-duty-001:

PWM-DUTY-001
~~~~~~~~~~~~

Duty commands SHALL be finite normalized floats in the
inclusive interval [0.0, 1.0].

.. _pwm-duty-002:

PWM-DUTY-002
~~~~~~~~~~~~

NaN, infinity and out-of-range values SHALL be rejected
with INVALID_ARGUMENT, without changing state or hardware.

.. _pwm-duty-003:

PWM-DUTY-003
~~~~~~~~~~~~

Updating one channel SHALL NOT change the other
channel's command, enable state or steady-state waveform.

.. _pwm-duty-004:

PWM-DUTY-004
~~~~~~~~~~~~

A successful SetDutyCycle SHALL store the accepted
command. A disabled channel SHALL remain physically inactive.

.. _pwm-duty-005:

PWM-DUTY-005
~~~~~~~~~~~~

GetDutyCycle SHALL return the last accepted command,
including when the channel is disabled; it SHALL NOT claim measured duty.

.. _pwm-duty-006:

PWM-DUTY-006
~~~~~~~~~~~~

When logically enabled, zero duty SHALL produce a
continuously inactive output and unity duty SHALL produce a continuously
active output. Endpoint implementation SHALL be verified on target.

.. _pwm-duty-007:

PWM-DUTY-007
~~~~~~~~~~~~

Interior commands SHALL be mapped to the nearest
realizable duty (ties toward the larger duty), using the actual hardware
granularity. The steady-state quantization error SHALL not exceed half
the spacing between adjacent realizable duties.

.. _pwm-duty-008:

PWM-DUTY-008
~~~~~~~~~~~~

Updates SHALL take effect by the end of the next complete
PWM period after successful return, unless a documented hardware limit
requires revising this requirement before baseline approval.

Channel management
------------------

.. _pwm-ch-001:

PWM-CH-001
~~~~~~~~~~

Each channel SHALL be independently enabled and disabled.

.. _pwm-ch-002:

PWM-CH-002
~~~~~~~~~~

Disabling one channel SHALL NOT interrupt the other channel
or stop the shared generator.

.. _pwm-ch-003:

PWM-CH-003
~~~~~~~~~~

Enable and Disable SHALL be idempotent and return OK when
the requested logical state is already established.

.. _pwm-ch-004:

PWM-CH-004
~~~~~~~~~~

Disable SHALL preserve the stored duty command and make
the physical output inactive. Enable SHALL apply the stored command.

.. _pwm-ch-005:

PWM-CH-005
~~~~~~~~~~

The disabled output SHALL remain inactive regardless of
stored duty. Inactive means low for the proposed active-high configuration;
electrical behavior shall be confirmed on target.

Validation
----------

.. _pwm-val-001:

PWM-VAL-001
~~~~~~~~~~~

All operations SHALL reject null instance pointers.

.. _pwm-val-002:

PWM-VAL-002
~~~~~~~~~~~

Channel operations SHALL reject invalid channel values
before indexing arrays or accessing hardware.

.. _pwm-val-003:

PWM-VAL-003
~~~~~~~~~~~

All operations except Init SHALL require an initialized
instance.

.. _pwm-val-004:

PWM-VAL-004
~~~~~~~~~~~

Init SHALL reject null configuration pointers; GetDutyCycle
SHALL reject null output pointers.

.. _pwm-val-005:

PWM-VAL-005
~~~~~~~~~~~

Argument validation failures SHALL NOT modify hardware,
instance state or caller output storage.

.. _pwm-val-006:

PWM-VAL-006
~~~~~~~~~~~

GetDutyCycle SHALL write its output only on success.
Caller-provided output storage SHALL be writable and shall not overlap
driver state. Configuration storage SHALL be readable during Init and
shall not overlap the instance.

Error handling and system fault recovery
----------------------------------------

.. _pwm-err-001:

PWM-ERR-001
~~~~~~~~~~~

Detectable hardware initialization failures SHALL return
IO. TivaWare void-returning operations SHALL NOT be treated as proof of
physical signal correctness.

.. _pwm-err-002:

PWM-ERR-002
~~~~~~~~~~~

If safe rollback cannot be established, the system SHALL
inhibit motor actuation and require fault recovery before further use.
The mechanism is a system integration obligation, not an implicit
guarantee of the PWM API.

Deinitialization
----------------

.. _pwm-deinit-001:

PWM-DEINIT-001
~~~~~~~~~~~~~~

Deinit SHALL disable both outputs before stopping the
owned generator.

.. _pwm-deinit-002:

PWM-DEINIT-002
~~~~~~~~~~~~~~

Successful Deinit SHALL clear initialized state,
channel enable flags and stored commands, and release ownership.

.. _pwm-deinit-003:

PWM-DEINIT-003
~~~~~~~~~~~~~~

Deinit SHALL NOT disable unrelated peripheral clocks
or alter unrelated PWM outputs or GPIO pins.

.. _pwm-deinit-004:

PWM-DEINIT-004
~~~~~~~~~~~~~~

After successful Deinit the instance SHALL be eligible
for reinitialization. Outputs SHALL remain inactive until explicit enable.

Concurrency
-----------

.. _pwm-con-001:

PWM-CON-001
~~~~~~~~~~~

The caller SHALL serialize all access to the shared
instance, including reads and channel operations on different channels.

.. _pwm-con-002:

PWM-CON-002
~~~~~~~~~~~

Init and Deinit SHALL execute with exclusive access to
the fixed hardware and resource ownership state.

.. _pwm-con-003:

PWM-CON-003
~~~~~~~~~~~

The driver SHALL NOT create RTOS locks, tasks or queues.

.. _pwm-con-004:

PWM-CON-004
~~~~~~~~~~~

The API SHALL NOT be called from an ISR in version 0.1.

.. _pwm-con-005:

PWM-CON-005
~~~~~~~~~~~

The composition root SHALL initialize the shared driver
before motor tasks access it and quiesce those tasks before Deinit.
