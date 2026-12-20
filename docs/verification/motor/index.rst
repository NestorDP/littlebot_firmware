.. _motor-verification:

Motor Driver Verification
=========================

This section defines the verification approach and evidence for the Littlebot
motor driver. The normative proposed behavior is described in
:ref:`motor-driver-contract`.

.. toctree::
   :maxdepth: 1

   verification_plan
   traceability_matrix
   verification_report
   baseline_review
   baseline_resolution

Verification is separated into host-based interface/backend tests and target
integration tests. A passing dependency regression is a prerequisite, not a
substitute for motor driver verification.
