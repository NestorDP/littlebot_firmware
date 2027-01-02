.. _build_tools_requirements:

Build Tools Requirements
========================

:Project: Littlebot Firmware
:Status: Proposed
:Scope: Host-side engineering environment and build automation

Purpose
-------

This document is the single authoritative requirements specification for
the development tools, dependency provisioning and Makefile operations.
See :ref:`makefile_design` and :ref:`tools_scripts_design` for design
details. Following :ref:`adr_engineering_documentation_structure`, this
cross-cutting engineering component belongs inside ``design/``, not in a
runtime firmware layer. Installation tutorials belong in ``getting_started/``;
verification plans, acceptance criteria and evidence in ``verification/``.

The baseline is the ``build_tools`` branch of ``NestorDP/littlebot_firmware``,
commit ``80ef1331864f9325fc5f2d1f484aa3c932e92b62``. The requirements
specify the target design, including existing build workflows and future
provisioning and hardware integration. Source inspection is not evidence
of compliance. All requirements are proposed; use of "shall" indicates a
mandatory capability within the applicable scope. Existing identifiers are
preserved. The TivaWare and Arm GNU Toolchain installers and their
lifecycle targets exist in this baseline; the lm4flash installer and
programming targets are proposed.

General environment requirements
--------------------------------

.. list-table::
   :header-rows: 1
   :widths: 24 76

   * - ID
     - Requirement
   * - ENV-GEN-001
     - The development environment shall support a documented GNU/Linux host baseline.
   * - ENV-GEN-002
     - The environment shall define approved tool versions or compatibility constraints in a version manifest and source dependency revisions through Git submodule pins.
   * - ENV-GEN-003
     - Environment commands shall return a nonzero status on failure and identify missing, incompatible or invalid dependencies.
   * - ENV-GEN-004
     - Environment checks shall not modify files, download or install dependencies.
   * - ENV-GEN-005
     - Project-managed tools and installation metadata shall be isolated under ``.tools/``, separate from source dependencies and build artifacts.
   * - ENV-GEN-006
     - Ordinary build, test, documentation and cleanup operations shall not silently install or update dependencies.
   * - ENV-GEN-007
     - Environment setup shall operate without root, sudo or unattended host package-manager changes; missing system tools shall be reported for manual installation.
   * - ENV-GEN-008
     - Dependency checks shall be scoped to the requested workflow; unrelated optional tools shall not block it.
   * - ENV-GEN-009
     - A failed provisioning operation shall not publish a partial installation or destroy an existing valid installation.
   * - ENV-GEN-010
     - Setup and cleanup shall confine modifications to declared project-owned paths and reject unsafe destinations.
   * - ENV-GEN-011
     - Generated local tool installations, installer artifacts and local metadata shall be excluded from version control.
   * - ENV-GEN-012
     - Setup shall initialize configured project-managed dependencies and report any host prerequisite requiring developer action.

Development tool requirements
-----------------------------

Tool requirements apply to the workflow shown. Exact versions not yet
approved remain open configuration decisions. The version manifest is the
authoritative record; documentation Python packages are specified by
``docs/requirements.txt``.

.. list-table::
   :header-rows: 1
   :widths: 23 32 45

   * - ID
     - Dependency
     - Requirement
   * - ENV-TOOL-001
     - GNU Make and standard host utilities
     - The host shall provide GNU Make supporting grouped targets (at least 4.3 for the current syntax), a compatible shell and the required filesystem utilities.
   * - ENV-TOOL-002
     - GNU Arm Embedded Toolchain
     - Firmware compilation shall use a compatible ``arm-none-eabi-`` GCC, binutils and target runtime supporting Cortex-M4F and the selected hard-float ABI. Managed provisioning is specified in ENV-ARM-001 through ENV-ARM-020.
   * - ENV-TOOL-003
     - Native GCC
     - Host tests shall use a native C11-capable toolchain with address and undefined-behavior sanitizer support when enabled.
   * - ENV-TOOL-004
     - Git
     - Source dependency setup shall initialize pinned Git submodule revisions.
   * - ENV-TOOL-005
     - Python, protoc, nanopb generator
     - Protocol generation shall use compatible tools and Python dependencies for the pinned nanopb version.
   * - ENV-TOOL-006
     - clang-format, clang-tidy, Bear
     - Code quality workflows shall provide formatting, static analysis and compilation database generation.
   * - ENV-TOOL-007
     - gcov, gcovr
     - Coverage shall use gcov compatible with the host compiler and gcovr supporting configured filters and reports.
   * - ENV-TOOL-008
     - Doxygen, Sphinx, Python packages
     - Documentation generation shall use Doxygen and the Sphinx environment specified by project configuration and ``docs/requirements.txt``.
   * - ENV-TOOL-009
     - Bash, SHA256 utility, extractor
     - SDK provisioning shall provide a supported shell, checksum utility and extractor compatible with the selected installer.
   * - ENV-TOOL-010
     - lm4flash (future)
     - Programming integration shall provide a revision-pinned lm4flash executable compatible with the target board. Managed provisioning is specified in ENV-LM4-001 through ENV-LM4-024.
   * - ENV-TOOL-011
     - OpenOCD (future)
     - Debug integration shall provide a versioned OpenOCD installation and approved board/interface configuration.
   * - ENV-TOOL-012
     - Browser (optional)
     - Report viewing shall support a configurable browser without requiring one for report generation.

Source dependency requirements
------------------------------

.. list-table::
   :header-rows: 1
   :widths: 24 76

   * - ID
     - Requirement
   * - ENV-SUB-001
     - Setup shall initialize ``third_party/FreeRTOS/Source``, ``third_party/nanopb`` and ``tests/third_party/unity`` at the recorded gitlink revisions.
   * - ENV-SUB-002
     - Setup shall not update submodules to unpinned revisions or overwrite uncommitted developer changes.
   * - ENV-SUB-003
     - Each workflow shall detect missing required submodules and report their expected locations.

TivaWare SDK requirements
-------------------------

Strategy A uses the complete SDK, extracted locally from a manually
supplied installer. The initial baseline is TivaWare 2.2.0.295 per the
repository README. The version manifest owns the approved version and
expected installer digest.

.. list-table::
   :header-rows: 1
   :widths: 24 76

   * - ID
     - Requirement
   * - ENV-TIVA-001
     - The installation script shall read the required SDK version from ``versions.env``.
   * - ENV-TIVA-002
     - The installation script shall verify that the required installer exists before new extraction.
   * - ENV-TIVA-003
     - The installation script shall validate the installer SHA256 checksum against an approved reference digest before extraction.
   * - ENV-TIVA-004
     - The installation script shall verify that the extraction utility is available before extraction.
   * - ENV-TIVA-005
     - The installation script shall extract the complete SDK into ``.tools/sdk/tivaware/``.
   * - ENV-TIVA-006
     - The installation script shall validate the extracted SDK structure.
   * - ENV-TIVA-007
     - The installation script shall record the installed SDK version and installer checksum.
   * - ENV-TIVA-008
     - The installation script shall support idempotent execution.
   * - ENV-TIVA-009
     - The installation script shall provide meaningful error messages.
   * - ENV-TIVA-010
     - The installation script shall operate without root privileges.
   * - ENV-TIVA-011
     - The installation script shall never store TI account credentials.
   * - ENV-TIVA-012
     - The installation script shall never automatically redistribute the SDK.
   * - ENV-TIVA-013
     - The installer shall be supplied manually under ``third_party/tivaware/``; setup shall not automate TI sign-in, SDK download or acceptance of vendor terms.
   * - ENV-TIVA-014
     - Validation shall confirm the headers, utility sources and driver library required by the firmware, and for a managed SDK validate recorded version and digest.
   * - ENV-TIVA-015
     - SDK cleanup shall remove only the managed extracted SDK and its metadata, preserving the original installer and external SDKs.
   * - ENV-TIVA-016
     - The managed SDK shall be the default after provisioning, while an explicit ``TIVAWARE_DIR`` override shall support external installations.
   * - ENV-TIVA-017
     - Installer and extracted SDK contents shall not be committed or included in automated shared artifacts or caches.

Arm GNU Toolchain requirements
------------------------------

The Arm GNU Toolchain provides the cross-compiler and target runtime for
the TM4C123GH6PM bare-metal firmware. The initial managed installation
supports Linux hosts with ``x86_64`` and ``aarch64`` architectures, provided
the selected release publishes a compatible host distribution for each.
The firmware target remains ``arm-none-eabi`` on both host architectures;
it is not the Linux host compiler. The current manifest pins Arm GNU Toolchain 14.3.rel1, GCC 14.3.1,
arm-none-eabi, and one URL and SHA256 per supported host. The manifest
remains authoritative for acquisition values.

Unlike TivaWare, the toolchain is intended to be downloaded automatically
from the approved official Arm distribution server during explicit setup.
The archive cache and the extracted installation have independent
lifecycles. See :ref:`tools_scripts_design` for the installation design.

.. list-table::
   :header-rows: 1
   :widths: 24 76

   * - ID
     - Requirement
   * - ENV-ARM-001
     - The installation script shall read the required Arm GNU Toolchain release version and the approved host-specific distribution configuration from ``tools/config/versions.env``.
   * - ENV-ARM-002
     - The installation script shall detect the host operating system and architecture before selecting a distribution. Initially support Linux ``x86_64`` and ``aarch64``; reject unsupported combinations with a diagnostic.
   * - ENV-ARM-003
     - The installation script shall select the approved bare-metal ``arm-none-eabi`` distribution matching the detected host and configured release. Reject absent or incomplete host-specific configuration.
   * - ENV-ARM-004
     - The installation script shall verify the availability of required download, checksum and extraction utilities before performing the corresponding operations.
   * - ENV-ARM-005
     - The installation script shall download an absent or invalid cached archive only from the approved official Arm distribution URL for the selected release and host, using HTTPS and retaining download errors. Network acquisition shall occur only during explicit setup.
   * - ENV-ARM-006
     - The installation script shall reuse previously downloaded archives only when their identity and SHA256 match the selected host-specific manifest entry. Do not redownload a valid archive.
   * - ENV-ARM-007
     - The installation script shall validate the archive SHA256 against the approved expected checksum before any extraction; a mismatch shall prevent installation.
   * - ENV-ARM-008
     - The installation script shall extract the verified archive into a fresh temporary directory within the managed workspace, preserving the complete distribution and rejecting unsafe archive paths.
   * - ENV-ARM-009
     - The installation script shall install the validated complete toolchain into ``.tools/toolchains/arm-none-eabi/``.
   * - ENV-ARM-010
     - The installation script shall validate the extracted toolchain structure, including executable compiler and binutils, target headers, libraries and runtime resources needed for the firmware.
   * - ENV-ARM-011
     - The installation script shall verify that the installed compiler reports the approved GCC version associated with the selected Arm GNU Toolchain release.
   * - ENV-ARM-012
     - The installation script shall verify the compiler target using its reported target triplet; it shall be ``arm-none-eabi``, distinct from the detected host architecture. Confirm the configured Cortex-M4F hard-float runtime is available.
   * - ENV-ARM-013
     - The installation script shall record the installed release, detected operating system and host architecture, selected archive identity, verified archive SHA256 and expected/reported GCC version in local installation metadata.
   * - ENV-ARM-014
     - The installation script shall support idempotent execution: an already valid matching installation shall be reused without downloading, extracting or replacing it, including when the cache has been removed.
   * - ENV-ARM-015
     - The installation script shall provide meaningful error messages, identify the failed operation and return a nonzero status on failure.
   * - ENV-ARM-016
     - The installation script shall operate without root privileges or sudo.
   * - ENV-ARM-017
     - The installation script shall preserve existing installations when download, extraction, validation or publication fails; do not silently replace incompatible or unverified toolchains.
   * - ENV-ARM-018
     - The installation script shall support independent, read-only installation verification using the manifest, installed metadata, required structure, compiler version and target. Verification shall not require the downloaded archive or network access.
   * - ENV-ARM-019
     - The installation script shall support removal of only the extracted managed toolchain and its installation metadata; provide separate removal of the managed download cache, preserving the installation and unrelated resources.
   * - ENV-ARM-020
     - The installation script shall avoid modifying system-wide compiler installations, host environment variables, shell startup files or package-manager state; resolve the managed executable prefix locally.

lm4flash requirements
---------------------

lm4flash is a host-side programming utility from the lm4tools upstream
project. It is provisioned from a pinned source commit and built for the
native Linux host, not the microcontroller. Initially support x86_64 and
aarch64 Linux hosts subject to native compiler and libusb availability.
The selected upstream revision remains to be approved and recorded in the
version manifest.

Unlike the Arm toolchain archive and TivaWare SDK, this tool is compiled
from source. The source cache, temporary build directory and installed
binary are independent. Firmware programming and USB permission
configuration are not part of installation or installation verification.

.. list-table::
   :header-rows: 1
   :widths: 24 76

   * - ID
     - Requirement
   * - ENV-LM4-001
     - The integration shall read the required full upstream source commit identifier and approved repository URL from ``tools/config/versions.env``.
   * - ENV-LM4-002
     - The integration shall detect the host operating system and architecture; initially support Linux ``x86_64`` and ``aarch64``, and reject unsupported hosts.
   * - ENV-LM4-003
     - The integration shall verify the availability of the native host C compiler, Git, GNU Make, pkg-config and required filesystem utilities before the corresponding build or acquisition operations.
   * - ENV-LM4-004
     - The integration shall verify the availability of the libusb-1.0 development headers and link libraries for the detected host; report missing prerequisites without installing system packages.
   * - ENV-LM4-005
     - The integration shall obtain missing source code from the approved official upstream lm4tools repository during explicitly requested setup only.
   * - ENV-LM4-006
     - The integration shall verify the downloaded source revision against the full pinned commit and confirm the required lm4flash source tree is available before building.
   * - ENV-LM4-007
     - The integration shall reuse previously downloaded source code when the approved commit and source integrity checks succeed; do not fetch a revision that is already available and valid.
   * - ENV-LM4-008
     - The integration shall build lm4flash using the native host compiler and native libusb dependencies, independently of the Arm firmware cross-compiler.
   * - ENV-LM4-009
     - The integration shall perform compilation using a fresh temporary build directory populated from the verified source revision without modifying the cached source.
   * - ENV-LM4-010
     - The integration shall install the validated executable into ``.tools/bin/lm4flash``.
   * - ENV-LM4-011
     - The integration shall validate the installed executable as a regular executable file for the detected host and confirm its hardware-independent version or help operation.
   * - ENV-LM4-012
     - The integration shall verify that required runtime libraries, including libusb when dynamically linked, can be resolved for the installed executable.
   * - ENV-LM4-013
     - The integration shall record the upstream URL, pinned source commit, host operating system and architecture, compiler identity, reported tool version and installed executable identity or checksum in local metadata.
   * - ENV-LM4-014
     - The integration shall support idempotent installation: reuse a matching valid installation without rebuilding or downloading, including when its source cache has been removed.
   * - ENV-LM4-015
     - The integration shall provide meaningful diagnostics identifying the failed operation and return a nonzero status on failure.
   * - ENV-LM4-016
     - The integration shall perform installation without root privileges or sudo.
   * - ENV-LM4-017
     - The integration shall preserve existing installations if source acquisition, compilation, validation or publication fails; never silently replace an incompatible or unverified installation.
   * - ENV-LM4-018
     - The integration shall support independent, read-only installation verification without source cache, native build tools or network access, using the manifest, metadata, executable identity and runtime validation.
   * - ENV-LM4-019
     - The integration shall support removal of the managed executable and its associated installation metadata, preserving other executables and the source cache.
   * - ENV-LM4-020
     - The integration shall support independent removal of cached lm4flash source code while preserving the installed executable, metadata and other tools.
   * - ENV-LM4-021
     - The integration shall avoid modifying system-wide installations, global environment variables, shell startup files or host package-manager state.
   * - ENV-LM4-022
     - The integration shall support explicit firmware programming through the Makefile using the selected firmware BIN artifact and a validated lm4flash executable; propagate programming failures.
   * - ENV-LM4-023
     - The integration shall keep USB permission configuration separate from tool installation; do not automatically install udev rules, change device permissions or request elevated privileges.
   * - ENV-LM4-024
     - The integration shall perform installation verification without requiring connected hardware; do not open a programmer, enumerate USB devices or program firmware during installation checks.

Firmware build requirements
---------------------------

.. list-table::
   :header-rows: 1
   :widths: 24 76

   * - ID
     - Requirement
   * - BUILD-FW-001
     - The default Makefile target shall build firmware for TM4C123GH6PM in the release configuration.
   * - BUILD-FW-002
     - The build shall support separate debug and release directories and reject unsupported configuration names.
   * - BUILD-FW-003
     - Compilation shall use C11, Cortex-M4F Thumb instruction set and a consistent hard-float ABI for the firmware and linked libraries.
   * - BUILD-FW-004
     - Project, generated and external source groups shall use their designated compilation rules and include paths.
   * - BUILD-FW-005
     - The build shall track affected source and header dependencies and regenerate required protocol outputs.
   * - BUILD-FW-006
     - The build shall generate ELF, BIN and MAP outputs under ``build/<configuration>/`` and provide size reporting.
   * - BUILD-FW-007
     - Protocol generation shall create matched nanopb C source and header outputs from the selected .proto inputs.
   * - BUILD-FW-008
     - Tool selection, supported build configurations and strict diagnostics shall be configurable.
   * - BUILD-FW-009
     - After prerequisites are available, building shall require neither network access nor connected hardware and shall propagate build errors.
   * - BUILD-FW-010
     - The build shall prevent reuse of objects built with incompatible options or compiler configurations.
   * - BUILD-FW-011
     - Parallel compilation shall preserve generator and link dependencies without conflicting output writes.
   * - BUILD-FW-012
     - The Makefile shall resolve the managed Arm executable prefix by default and preserve an explicit ``CROSS_COMPILE`` override. It shall not silently fall back to a system compiler when a managed installation is missing.

Makefile operations
-------------------

.. list-table::
   :header-rows: 1
   :widths: 24 76

   * - ID
     - Requirement
   * - BUILD-OP-001
     - The Makefile shall expose ``setup-tivaware``, ``check-tivaware`` and ``clean-tivaware`` for the SDK lifecycle.
   * - BUILD-OP-002
     - The Makefile shall expose ``setup`` and ``check-environment`` to provision and validate the selected environment.
   * - BUILD-OP-003
     - The ``clean`` target shall remove only compilation artifacts of the selected firmware configuration, preserving sources, submodules, installers and tools.
   * - BUILD-OP-004
     - Dedicated cleanup targets shall independently remove test, coverage and generated documentation outputs.
   * - BUILD-OP-005
     - The ``distclean`` target shall remove generated build and protocol outputs without removing managed tools or original dependency inputs.
   * - BUILD-OP-006
     - The ``help`` target shall describe supported public targets and options without a fully provisioned environment.
   * - BUILD-OP-007
     - Setup, environment validation and safe cleanup entry points shall operate before firmware-specific dependencies are provisioned.
   * - BUILD-OP-008
     - Public targets shall propagate errors from subordinate operations.
   * - BUILD-OP-009
     - The Makefile shall expose ``setup-toolchain``, ``check-toolchain``, ``clean-toolchain`` and ``clean-toolchain-cache`` to manage the Arm toolchain and its cache independently.
   * - BUILD-OP-010
     - The toolchain lifecycle targets shall operate on the project-managed installation and cache only, without requiring the ARM compiler, TivaWare, initialized submodules or other firmware build prerequisites.
   * - BUILD-OP-011
     - The Makefile shall expose ``setup-lm4flash``, ``check-lm4flash``, ``clean-lm4flash`` and ``clean-lm4flash-cache`` for independent management of the native tool and its cached source.

Code quality and host verification
----------------------------------

.. list-table::
   :header-rows: 1
   :widths: 24 76

   * - ID
     - Requirement
   * - BUILD-QUAL-001
     - The Makefile shall support formatting and non-mutating formatting checks, including selected-file operations.
   * - BUILD-QUAL-002
     - Compilation database generation shall reflect the selected firmware configuration.
   * - BUILD-QUAL-003
     - Static analysis shall support configuration validation and analysis of selected firmware sources.
   * - BUILD-QUAL-004
     - The aggregate quality target shall perform formatting checks, strict compilation, analysis and host tests.
   * - BUILD-TEST-001
     - Host tests shall run using Unity and controlled hardware mocks without target hardware.
   * - BUILD-TEST-002
     - Host verification shall support all tests, selected components, selected test files and mock/integration self-tests.
   * - BUILD-TEST-003
     - Host test outputs shall be isolated from firmware and incompatible instrumentation configurations.
   * - BUILD-TEST-004
     - Host tests shall enable address and undefined-behavior sanitizers by default where supported, with an explicit override.
   * - BUILD-TEST-005
     - Test execution shall summarize results and return a failing status if any selected executable fails.
   * - BUILD-COV-001
     - Coverage shall instrument native tests in component-specific build directories, isolated from normal or sanitizer-instrumented test outputs.
   * - BUILD-COV-002
     - Coverage shall support overall/component-specific filters and HTML/XML reports.
   * - BUILD-COV-003
     - Coverage shall evaluate configured line and branch thresholds and fail when they are unmet.
   * - BUILD-COV-004
     - Coverage shall prevent stale execution data from affecting results.

Documentation generation
------------------------

.. list-table::
   :header-rows: 1
   :widths: 24 76

   * - ID
     - Requirement
   * - BUILD-DOC-001
     - The Makefile shall generate Doxygen and Sphinx HTML using the repository configuration.
   * - BUILD-DOC-002
     - Sphinx generation shall follow Doxygen generation where source-derived API references require XML.
   * - BUILD-DOC-003
     - Documentation checks shall treat Sphinx warnings as failures and propagate generation errors.
   * - BUILD-DOC-004
     - Generated documentation shall be separated from authored sources and have dedicated view and cleanup targets.

Hardware programming and debugging
----------------------------------

.. list-table::
   :header-rows: 1
   :widths: 24 76

   * - ID
     - Requirement
   * - BUILD-HW-001
     - Programming and debugging shall be explicit operations, never side effects of ordinary builds or tests.
   * - BUILD-HW-002
     - The Makefile shall provide a programming entry point using the selected BIN and a validated lm4flash tool.
   * - BUILD-HW-003
     - The Makefile shall provide a debug-server entry point using OpenOCD and the approved adapter/board configuration.
   * - BUILD-HW-004
     - Hardware operations shall report missing devices, insufficient permissions and tool failures without changing system permissions automatically.

Traceability
------------

The two design documents map requirement groups (including ENV-ARM-001
through ENV-ARM-020 and ENV-LM4-001 through ENV-LM4-024) to Makefile sections and
script responsibilities. Detailed requirement-to-test mappings, acceptance
criteria and evidence belong in ``docs/verification/``. None of these
requirements is declared verified by this document.
