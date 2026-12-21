.. _encoder-verification-report:

Encoder Driver Verification Report
==================================

:Revision: 0.1
:Status: Initial report template; no verification executed
:Date: 2026-12-21
:Plan: :ref:`encoder-verification-plan`
:Matrix: :ref:`encoder-traceability-matrix`

1. Configuration under test
---------------------------

.. list-table::
   :header-rows: 1

   * - Item
     - Actual value
   * - Implementation commit and branch
     - TBD (legacy source review commit is not the refactored DUT)
   * - Contract / requirements / plan revision and approval
     - v0.1 proposed / approval pending
   * - TivaWare, host compiler, Unity, sanitizer, gcovr
     - TBD
   * - Hardware revision, encoder part, supply, wiring, profile
     - TBD per side; see HW-01..08
   * - Calibration counts/wheel revolution and sign
     - TBD per side
   * - Min/max sample time, physical rate bound, timer source and jitter
     - TBD
   * - Test fixture, instruments, calibration and independent inhibit
     - TBD
   * - Reviewer / operator / dates
     - TBD

2. Execution and evidence
-------------------------

Allowed result values: NOT RUN, PASS, FAIL, BLOCKED, N/A (approved
applicability), DEFERRED (approved disposition). An unexecuted objective
has no evidence path. For each run record command, date, environment,
DUT commit, objective/case IDs, actual and expected result, logs and
defects. Planned evidence locations below must be created by actual
test execution, not by this documentation task.

.. list-table::
   :header-rows: 1
   :widths: 26 20 54

   * - Objective ID
     - Result
     - Evidence / finding
   * - RV-ENCODER-001
     - NOT RUN
     - TBD
   * - RV-ENCODER-002
     - NOT RUN
     - TBD
   * - RV-ENCODER-003
     - NOT RUN
     - TBD
   * - RV-ENCODER-004
     - NOT RUN
     - TBD
   * - RV-ENCODER-005
     - NOT RUN
     - TBD
   * - RV-ENCODER-006
     - NOT RUN
     - TBD
   * - UT-ENCODER-001
     - NOT RUN
     - TBD
   * - UT-ENCODER-002
     - NOT RUN
     - TBD
   * - UT-ENCODER-003
     - NOT RUN
     - TBD
   * - UT-ENCODER-004
     - NOT RUN
     - TBD
   * - UT-ENCODER-005
     - NOT RUN
     - TBD
   * - UT-ENCODER-006
     - NOT RUN
     - TBD
   * - UT-ENCODER-007
     - NOT RUN
     - TBD
   * - UT-ENCODER-008
     - NOT RUN
     - TBD
   * - UT-ENCODER-009
     - NOT RUN
     - TBD
   * - UT-ENCODER-010
     - NOT RUN
     - TBD
   * - UT-ENCODER-011
     - NOT RUN
     - TBD
   * - UT-ENCODER-012
     - NOT RUN
     - TBD
   * - UT-ENCODER-013
     - NOT RUN
     - TBD
   * - UT-ENCODER-014
     - NOT RUN
     - TBD
   * - CT-ENCODER-001
     - NOT RUN
     - TBD
   * - CT-ENCODER-002
     - NOT RUN
     - TBD
   * - CT-ENCODER-003
     - NOT RUN
     - TBD
   * - CT-ENCODER-004
     - NOT RUN
     - TBD
   * - IT-ENCODER-001
     - NOT RUN
     - TBD
   * - IT-ENCODER-002
     - NOT RUN
     - TBD
   * - IT-ENCODER-003
     - NOT RUN
     - TBD
   * - IT-ENCODER-004
     - NOT RUN
     - TBD
   * - IT-ENCODER-005
     - NOT RUN
     - TBD
   * - IT-ENCODER-006
     - NOT RUN
     - TBD
   * - IT-ENCODER-007
     - NOT RUN
     - TBD

3. Quantitative summary
-----------------------

.. list-table::
   :header-rows: 1
   :widths: 28 18 18 18 18

   * - Level
     - Planned
     - PASS
     - FAIL
     - NOT RUN
   * - RV
     - 6
     - 0
     - 0
     - 6
   * - UT
     - 14
     - 0
     - 0
     - 14
   * - CT
     - 4
     - 0
     - 0
     - 4
   * - IT
     - 7
     - 0
     - 0
     - 7
   * - Total
     - 31
     - 0
     - 0
     - 31

Line coverage: NOT MEASURED. Branch coverage: NOT MEASURED.
Host sanitizer outcomes: NOT RUN. Target experiments: NOT RUN.
Physical board approval: OPEN. Requirements acceptance: OPEN.

4. Evidence organization (proposed)
-----------------------------------

::

   evidence/encoder/<commit>/<run-id>/
       configuration.rst
       review/
       host/unit/
       host/component/
       host/coverage/
       target/
       defects.rst

Preserve machine-readable coverage and test summaries, raw calibration
and waveform data, build/analysis logs, and exact reproduction steps.
Attach reviewed findings and identify failed-case reruns. Do not commit
large instrument binaries unless repository policy allows; use stable
evidence references.

5. Final disposition
--------------------

:Baseline approval: Pending
:Component verification: Not started
:Target acceptance: Not started
:System integration acceptance: Not started
:Approved deferrals: None
:Approver/date: TBD

A separate maintainer decision is needed to release this component for
Motor integration. Host success cannot establish as-built electrical
or physical acceptance.
