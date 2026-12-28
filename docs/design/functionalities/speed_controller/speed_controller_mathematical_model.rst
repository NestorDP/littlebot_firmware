.. _speed-controller-mathematical-model:

Speed Controller Mathematical Model
===================================

:Revision: 0.1
:Status: Proposed initial discrete PI reference (PID with derivative gain zero)

Scope and quantities
--------------------

The reference behavior is a discrete PI controller for one wheel, with
persistent integrator, direction-constrained effort, conditional anti-windup
and explicit reset/hold semantics. A future PID derivative term, feedforward
or TinyML policy requires a separate reviewed model and verification while
preserving the interface contract. No gains, motor parameters, sample period,
settling-time or performance threshold are assumed.

.. list-table::
   :header-rows: 1

   * - Quantity
     - Definition / unit
   * - r[k]
     - Signed desired wheel angular velocity (rad/s).
   * - y[k]
     - Signed net-average angular velocity from MotorDriverSample (rad/s).
   * - s[k]
     - Sign of nonzero authorized reference (+1 or -1), dimensionless.
   * - delta_t[k]
     - Valid measured interval elapsed_us / 1e6 (s), not assumed task period.
   * - e[k]
     - Direction-projected tracking error (rad/s).
   * - Kp
     - Nonnegative proportional gain (normalized effort per rad/s).
   * - Ki
     - Nonnegative integral gain (normalized effort per rad), using seconds.
   * - I[k]
     - Persistent integral contribution in normalized effort units.
   * - Umax
     - Approved effort magnitude limit, 0 < Umax <= 1.
   * - Imin, Imax
     - Finite integrator bounds containing zero, Imin <= 0 <= Imax.
   * - u[k]
     - Signed normalized effort, dimensionless, sent to MotorDriver.

No velocity conversion is performed here: the interface already supplies
wheel radians and radians/s. If external commands use another unit, the
communication boundary must explicitly convert to rad/s. The backend
defines relative origin, interval, counts and direction provenance.
For reference only, a valid wheel count increment delta_n at effective N
counts per wheel revolution corresponds to delta_theta = 2*pi*delta_n/N;
net-average y = delta_theta/delta_t. The Encoder owns this calculation,
not the Speed Controller.

Direction-constrained PI
------------------------

For a nonzero authorized reference, project feedback onto the authorized
direction:

.. math::

   s_k = \operatorname{sign}(r_k),\quad e_k = s_k(r_k-y_k)

Compute a candidate integrator using measured acquisition interval:

.. math::

   I^*_k = \operatorname{clip}(I_{k-1}+K_i e_k\Delta t_k,I_{\min},I_{\max})

.. math::

   v^*_k = K_p e_k + I^*_k

Conditional integration prevents further windup at the bounds: retain
I[k-1] if v* > Umax and e > 0, or v* < 0 and e < 0; otherwise accept I*.
Recompute the effort from the selected integral, not the discarded candidate.

.. math::

   v_k = \operatorname{clip}(K_p e_k+I_k,0,U_{\max}),\qquad u_k=s_k v_k

The one-sided magnitude clamp prevents a PI overspeed response from
commanding the opposite bridge direction as active braking. Reverse
tracking uses a signed negative effort only after the root-authorized
reversal policy. If zero reference, request coast and reset history.
If computed effort is zero during otherwise valid tracking, use zero/coast
and commit the candidate integral only when Stop or zero-effort actuation
succeeds. Neither case asserts physical standstill.

On the first usable sample after reset/re-authorization, use proportional
action with I=0; do not integrate elapsed time across the hold or prior
direction. Subsequent consecutive valid, authorized samples use their
reported interval. Check timestamp continuity (within approved backend
semantics), positive elapsed interval and configured timing bounds. Do not
integrate over stale, failed or discontinuous acquisition. Reset history
when command expires, authorization is withdrawn, direction changes, hint
changes, controller faults, or acquisition is held. On failed actuation,
discard the candidate state; request the contract-defined hold or fault.

All parameter and arithmetic intermediates must be finite; if overflow,
nonfinite or invalid interval is detected, do not dispatch new nonzero effort.
Bounds are validated before arming. Control state is committed only after a
valid actuation response. No integration or differentiation during startup
origin establishment, NOT_READY, faults or unauthorized cycles.

Numerical examples (synthetic, not tuned gains)
-----------------------------------------------

For unit verification only: Kp=0.1, Ki=0.2, Imin=-0.5, Imax=0.5,
Umax=0.8, initial I=0, and elapsed interval 0.1 s after the first
proportional-only cycle. For these synthetic examples configure a reference
limit of at least 20 rad/s and a bound accepting the stated interval. These
values do not define a target operating point.

.. list-table::
   :header-rows: 1

   * - Independent example
     - Expected result
   * - r=2, y=1, previous I=0, first authorized sample
     - e=1; u=+0.1, I=0.
   * - r=2, y=1, previous I=0, consecutive sample
     - e=1, I*=0.02; u=+0.12.
   * - r=-2, y=-1, previous I=0, consecutive authorized reverse sample
     - e=1, I*=0.02; u=-0.12.
   * - r=20, y=0, previous I=0
     - e=20, I*=0.4; v*=2.4 > Umax; freeze I=0; u=+0.8.
   * - r=2, y=3, previous I=0
     - e=-1, I*=-0.02; v*=-0.12 < 0; freeze I=0; request coast (zero).
   * - r=0 or feedback/permit invalid
     - No new nonzero effort; reset/hold per contract.

Use a higher-precision numerical oracle and tolerances justified for the
chosen C floating-point representation. This is not a model of L298N
voltage, torque or motor dynamics, nor evidence of closed-loop stability.
Identify motor/encoder behavior, saturation/dead zone, battery variation,
loading and loop delays experimentally before approving gains and timing.

Validation metrics
------------------

Record setpoint tracking error (steady-state/RMS), rise/settling time,
overshoot, effort saturation and direction transitions, disturbance
response and computational cost under representative safe scenarios.
Quantitative limits and test profiles remain TBD; no closed-loop
performance acceptance is assumed. See :ref:`speed-controller-verification-plan`.
