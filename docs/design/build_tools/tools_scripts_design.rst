.. _tools_scripts_design:

Tools Scripts Design
====================

:Project: Littlebot Firmware
:Status: Proposed
:Scope: Host-side tool provisioning and validation

Purpose
-------

This page defines the intended tool scripts, inputs, outputs and lifecycle
operations. Normative requirements are in :ref:`build_tools_requirements`;
public Makefile entry points are defined in :ref:`makefile_design`.

The reviewed ``build_tools`` branch at commit
``9a0055aa3b1fd141532a93db7ed774ae6a816a35`` has no shell scripts or
version manifest in the repository tree. Everything below is a proposed
design, not existing implementation.

Proposed repository layout
--------------------------

.. code-block:: text

   littlebot_firmware/
   |-- Makefile
   |-- tools/                        # tracked project automation
   |   |-- versions.env
   |   +-- scripts/
   |       |-- environment.sh
   |       |-- setup_submodules.sh
   |       |-- setup_tivaware.sh
   |       |-- setup_lm4flash.sh      # future
   |       |-- setup_openocd.sh       # future
   |       +-- common.sh
   |-- third_party/
   |   |-- FreeRTOS/Source/          # Git submodule
   |   |-- nanopb/                   # Git submodule
   |   +-- tivaware/                 # tracked placeholder only
   |       +-- <installer>.exe       # manual, untracked
   |-- tests/third_party/unity/       # Git submodule
   |-- .tools/                       # ignored local installations
   |   |-- sdk/tivaware/
   |   |   +-- .littlebot-install.env
   |   |-- bin/
   |   |-- src/
   |   |-- build/
   |   |-- state/
   |   +-- venv/                    # optional Python environment
   +-- build/                       # firmware/verification artifacts

The scripts and nonsecret manifest are tracked in tools/. The SDK input
directory tracks only a placeholder such as .gitkeep; vendor installers
and the entire .tools/ tree are ignored. The installed SDK location is
fixed by Strategy A. The exact hardware tool layout remains proposed.

Version manifest
----------------

The proposed tools/versions.env owns approved tool versions and installer
identity. FreeRTOS, nanopb and Unity remain pinned by Git submodule
gitlinks. Documentation Python packages remain specified by
docs/requirements.txt.

Illustrative schema only::

   TIVAWARE_VERSION=2.2.0.295
   TIVAWARE_INSTALLER=<approved-installer-filename>
   TIVAWARE_SHA256=<approved-64-hex-digest>

The placeholders are not executable configuration. The actual installer
filename and reference digest must be supplied and reviewed before
enabling extraction. Do not derive the expected hash from an arbitrary
installer during the same validation operation. Validate the filename
as a basename, reject unsafe paths, and parse manifest keys/values as
data rather than executing arbitrary shell code. No credentials belong
in the manifest. Add tool versions and compatibility constraints once
approved, rather than inventing version values.

Script inventory
----------------

.. list-table::
   :header-rows: 1
   :widths: 34 21 45

   * - Script
     - Status
     - Responsibility
   * - ``common.sh``
     - Proposed
     - Shared repository-root resolution, safe path validation, manifest parsing, logging and tool checks.
   * - ``setup_tivaware.sh``
     - Proposed, first priority
     - Install/check/clean the complete locally managed SDK.
   * - ``setup_submodules.sh``
     - Proposed
     - Initialize and validate pinned source dependencies.
   * - ``environment.sh``
     - Proposed
     - Coordinate setup and read-only environment checks by profile.
   * - ``setup_lm4flash.sh``
     - Future
     - Provision/check the approved lm4flash tool.
   * - ``setup_openocd.sh``
     - Future
     - Provision/check OpenOCD and its required resources.

Shared operation conventions
----------------------------

Scripts accept explicit operations, return zero on success and nonzero
on failure, and produce actionable diagnostics. Resolve the canonical
repository root from the script location. Reject destructive paths
outside the managed tree, including escaping symlinks. Use quoted
arguments, checked command exit statuses, staging directories and
cleanup handlers. Serialize concurrent changes to the same installation.

Check mode is read-only and does not use the network. Installation is
explicit, noninteractive where practical, without sudo, root or
unattended global package installation. Report missing host prerequisites
for the developer to resolve. Network acquisition is allowed only for
explicit approved dependency setup other than TivaWare. Never log
credentials. Requirements: ENV-GEN-001 through ENV-GEN-012,
BUILD-OP-007/008.

Environment orchestration
-------------------------

``environment.sh setup <profile>`` checks required host tools, initializes
clean pinned submodules and provisions configured project-managed
dependencies. It delegates the SDK and future hardware tool lifecycle
to specialized scripts. It finishes with validation and reports failure
if a required component cannot be provided. It does not install system
packages globally.

``environment.sh check <profile>`` checks only the selected dependencies,
without modification or downloads. Proposed profiles:

.. list-table::
   :header-rows: 1
   :widths: 26 74

   * - Profile
     - Scope
   * - firmware
     - GNU Make, ARM toolchain, FreeRTOS, nanopb/generator and SDK.
   * - host-tests
     - Native compiler, Unity, mocks, SDK headers where current rules need them, and default sanitizer support.
   * - quality
     - Formatting, static analysis, Bear and applicable firmware/test prerequisites.
   * - coverage
     - Host test prerequisites, gcov and gcovr.
   * - docs
     - Doxygen, Sphinx and configured Python packages.
   * - hardware
     - Approved lm4flash and OpenOCD tools (future).
   * - all
     - All configured, implemented profiles, not unavailable future features.

A project-local Python virtual environment may be used for documentation
dependencies when that provisioning workflow is implemented. Unsupported
profiles are reported, never silently treated as installed.

Submodule lifecycle
-------------------

``setup_submodules.sh install`` initializes the required recorded Git
submodules recursively, without updating to upstream HEAD. Check for
local changes before updating, and require an explicit developer
decision if changes would be overwritten. ``setup_submodules.sh check``
validates required paths and checked-out gitlink revisions without
altering worktrees. It reports dirty or incompatible states. Do not
delete submodule worktrees automatically.

Requirements: ENV-SUB-001 through ENV-SUB-003, ENV-TOOL-004.

TivaWare lifecycle
------------------

Script: ``tools/scripts/setup_tivaware.sh``.

The developer manually obtains the complete installer and supplies it
in third_party/tivaware/. The script does not download the vendor SDK,
accept vendor terms, authenticate or store TI account credentials.
This is a local installation engineering policy, not a grant of
redistribution rights.

.. list-table:: Proposed interface
   :header-rows: 1
   :widths: 24 46 30

   * - Operation
     - Responsibility
     - Make target
   * - install
     - Validate installer and provision managed SDK.
     - setup-tivaware
   * - check
     - Validate selected SDK and applicable metadata.
     - check-tivaware
   * - clean
     - Remove managed SDK and its marker only.
     - clean-tivaware

Inputs: manifest version, installer basename, approved SHA256 and the
manually supplied installer. Dependencies: Bash, checksum utility,
standard filesystem utilities and a verified compatible extractor.
7-Zip is a candidate, not an approved extraction command; validate it
against the actual installer before implementation. Output: complete
SDK under .tools/sdk/tivaware/ plus a nonsecret marker.

Installation sequence
~~~~~~~~~~~~~~~~~~~~~

.. code-block:: text

   Resolve root, manifest and managed path
                     |
                     v
   Matching valid managed SDK already installed?
          | yes                       | no
          v                           v
   Return success              Check installer and extractor
                                      |
                                      v
                               Verify approved SHA256
                                      |
                                      v
                               Extract to staging directory
                                      |
                                      v
                               Validate complete SDK structure
                                      |
                                      v
                               Record provenance in staging
                                      |
                                      v
                               Publish validated installation
                                      |
                                      v
                               Return success

A matching, structurally valid managed SDK is a successful idempotent
no-op. This fast path need not require the archive to remain present;
ENV-TIVA-002/003/004 apply to new extraction or reinstallation. New
extraction always validates the exact installer digest. Extract the
complete contents into a fresh staging directory inside the local
managed workspace, without executing the Windows installer. Check
that the extractor handles archive paths safely and normalize any
wrapper directory. Never publish partial output.

Do not overwrite an incompatible existing installation silently.
Require explicit developer action for replacement; stage and validate
before replacing and preserve the previous valid SDK if extraction
or validation fails.

Required SDK structure
~~~~~~~~~~~~~~~~~~~~~~

At minimum validate resources used by the current build, for example:

.. code-block:: text

   .tools/sdk/tivaware/
   |-- inc/
   |   +-- hw_memmap.h
   |-- driverlib/
   |   |-- gpio.h
   |   |-- pwm.h
   |   |-- qei.h
   |   +-- gcc/libdriver.a
   |-- utils/
   |   |-- uartstdio.h
   |   +-- uartstdio.c
   +-- .littlebot-install.env

This is an operational subset, not the complete SDK listing. Verify all
headers and library paths needed by the selected configuration against
the actual installer; perform build/link verification separately.

Installation metadata and check
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Write the marker after validating the staged SDK, prior to publication.
It records nonsecret SDK version, verified installer digest and filename.

Illustrative marker schema::

   SDK_VERSION=2.2.0.295
   INSTALLER_SHA256=<verified-digest>
   INSTALLER_NAME=<installer-basename>

Check compares its version/digest to the approved manifest and checks
the SDK structure. The marker records provenance, not cryptographic
integrity of every extracted file. An optional read-only installer
rehash can be performed if the installer is still available.

External SDK override
~~~~~~~~~~~~~~~~~~~~~

An explicit TIVAWARE_DIR may select an external SDK for compilation.
Check validates its required layout and version evidence. When version
or provenance cannot be established, report it as unverified rather
than claiming managed installation validation. The Makefile passes
the effective override to check. Install and clean always operate
only on the fixed managed path, never on the external override.

Cleanup and failures
~~~~~~~~~~~~~~~~~~~~

Cleanup is idempotent: if managed SDK is absent, return success. Remove
only the validated managed SDK tree and its marker; preserve original
installer, other tools and external SDKs.

Missing archive, invalid manifest/digest, unavailable extractor, unsafe
path or invalid SDK structure yields a nonzero result and corrective
diagnostic. Remove temporary files created during a failed operation
only. The SDK is not published, committed, or included in automated
shared caches or artifacts.

Requirements: ENV-TIVA-001 through ENV-TIVA-017, ENV-GEN-003 through
ENV-GEN-011, ENV-TOOL-009, BUILD-OP-001.

Future hardware-tool scripts
----------------------------

setup_lm4flash.sh
~~~~~~~~~~~~~~~~~

Install mode resolves the approved lm4tools source revision or release,
checks build prerequisites and provisions a local executable (proposed
.tools/bin/lm4flash). Check mode validates selected executable,
version/revision and basic execution capability without opening USB
hardware. Exact build method, source and version are pending.
The script neither flashes firmware nor installs host USB rules.

setup_openocd.sh
~~~~~~~~~~~~~~~~

Install mode resolves an approved OpenOCD release/source revision or
validates a supported host-provided installation, depending on the
chosen provisioning strategy. Preserve required configuration and
resource files, not simply the executable. Check mode validates version
and board/adapter configuration without connecting hardware.
The script does not start a debug server or change permissions.

Both scripts use reviewed versions, local installation, safe staging
and clear provenance. Explicit external-tool overrides may be checked
but are outside installation/cleanup ownership. Makefile hardware
targets perform opted-in device operations separately.

Requirements: ENV-TOOL-010/011, ENV-GEN-002 through ENV-GEN-012,
BUILD-HW-001 through BUILD-HW-004.

Implementation sequence
-----------------------

#. Define manifest schema, approved installer filename and SHA256.
#. Validate extractor against the exact installer; add explicit ignore rules.
#. Implement common helpers and TivaWare install/check/clean modes.
#. Add Makefile SDK targets and managed default; resolve bootstrap dependencies.
#. Implement submodule lifecycle and environment orchestration.
#. Select hardware tool versions, provisioning strategies and board configuration.
#. Implement future hardware tool scripts and public hardware targets.

Detailed verification procedures and evidence belong in
docs/verification/, not in this design document.
