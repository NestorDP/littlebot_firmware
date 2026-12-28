.. _speed-controller-requirements:

Speed Controller Requirements
=============================

:Revision: 0.1
:Status: Proposed; not approved or verified

These new SC requirements define the functionality layer and specialize applicable MotorDriver contract obligations. They do not supersede MD or concrete Motor/Encoder/PWM requirements. PI is a proposed first algorithm; approval and tuning remain pending.
Each identifier is stable after review. The parent/related column in the
traceability matrix distinguishes portable-contract links and unresolved
upstream system requirements; it is not a claim of formal SRS allocation.
See :ref:`speed-controller-contract`,
:ref:`speed-controller-design` and
:ref:`speed-controller-traceability-matrix`.

.. _sc-arch-001:

SC-ARCH-001
-----------

The Speed Controller shall depend on the portable MotorDriver API and injected bounded clock/authorization services, not on concrete Motor, Encoder, PWM, GPIO, TivaWare, ROS or RTOS APIs.

.. _sc-life-001:

SC-LIFE-001
-----------

Each controller shall use caller-owned independent state and one valid borrowed MotorDriver view, validate configuration before initialization, start in hold, and not initialize, unbind or deinitialize borrowed hardware.

.. _sc-life-002:

SC-LIFE-002
-----------

The controller shall reject invalid required pointers and invalid lifecycle operations before normal dispatch; an invalid required output pointer shall not be written, and rejected initialization shall preserve prior state.

.. _sc-life-003:

SC-LIFE-003
-----------

The controller shall maintain explicit hold, tracking, reversal-pending and latched fault behavior; Reset shall not clear a latched fault, and only root-controlled recovery shall permit reinitialization/rearm.

.. _sc-cmd-001:

SC-CMD-001
----------

The controller shall accept only finite signed references in approved units and range with explicit current command identity, validity and authorization; invalid, expired or unauthorized references shall never generate a new nonzero effort.

.. _sc-fb-001:

SC-FB-001
---------

Under external serialization, the controller shall obtain the monotonic timestamp immediately before one normal MotorDriver_Sample call per eligible cycle and preserve coherent feedback and direction provenance.

.. _sc-fb-002:

SC-FB-002
---------

The controller shall validate finite feedback, relevant time/interval bounds, timestamp continuity, sample age and direction source; it shall not use stale or failed acquisition as new feedback or represent NOT_READY as zero velocity.

.. _sc-alg-001:

SC-ALG-001
----------

The initial controller shall implement the approved discrete PI model with independent persistent integrator and measured valid elapsed interval, using proportional-only action on first sample after reset/re-authorization; no history shall be integrated across discontinuity or hold.

.. _sc-alg-002:

SC-ALG-002
----------

The PI law shall bound the candidate integral, apply conditional anti-windup, and produce finite effort in the approved magnitude range within [-1, 1]; clamp magnitude to prevent opposite-direction active braking.

.. _sc-alg-003:

SC-ALG-003
----------

The controller shall validate finite arithmetic and commit candidate numerical history only following successful actuation/coast of a valid tracking cycle; failure, stale feedback, unauthorized cycle or command/direction reset shall discard or reset the candidate as defined in the contract.

.. _sc-act-001:

SC-ACT-001
----------

Immediately before nonzero effort, the controller shall re-evaluate command age, feedback age, deadline, arm generation and root permission, and invoke at most one normal effort operation per cycle; an unmet condition shall request coast if allowed.

.. _sc-act-002:

SC-ACT-002
----------

A zero reference or non-fatal hold shall request coast through MotorDriver_Stop where permitted, reset history, and report confirmed zero effort only on OK; no claim of wheel standstill or active braking.

.. _sc-dir-001:

SC-DIR-001
----------

Opposite-direction requests shall enter reversal hold/coast, reset history and require root-approved reauthorization before nonzero actuation; explicit changed hint preparation shall be delegated only under root approval, invalidate old authorization and require a new successful sample. No implicit hint change or retry.

.. _sc-err-001:

SC-ERR-001
----------

The controller shall distinguish NOT_READY, reversal/hint rejections and capability results from fatal dependency failures according to the contract, preserve relevant primary and cleanup status and not retry or issue ordinary Stop on a known faulted backend.

.. _sc-err-002:

SC-ERR-002
----------

Fatal dependency, invalid operational binding/clock, numerical failure or unsuccessful Stop shall latch local fault and request independent root inhibit and controlled recovery; no automatic reactivation.

.. _sc-out-001:

SC-OUT-001
----------

On a valid output object the controller shall report cycle result with explicit feedback and accepted-effort validity, coherent sample identity/time and relevant errors; do not fabricate values or publish stale observations as new.

.. _sc-con-001:

SC-CON-001
----------

The controller shall require external serialization of complete operations, avoid heap allocation, retained temporary pointers, blocking I/O and unbounded loops, and have independently measurable execution cost.

.. _sc-ver-001:

SC-VER-001
----------

Verification shall include numerical oracle, host production controller with mock MotorDriver and deterministic injected services, and target characterization of closed-loop response, timing and operating limits before approving gains and performance.
