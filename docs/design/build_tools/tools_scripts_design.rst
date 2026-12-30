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
``b8ae7b572e8be537347e5fb42243cd3ee52ff633`` contains the TivaWare setup script,
version manifest and Makefile lifecycle targets. The Arm toolchain
installer, aggregate environment and future hardware scripts below are
proposed. Repository layout follows ADR-016.

Proposed repository layout
--------------------------

.. code-block:: text

   littlebot_firmware/
   |-- Makefile
   |-- tools/                        # tracked project automation
   |   |-- config/
   |   |   +-- versions.env
   |   +-- scripts/
   |       |-- environment.sh
   |       |-- setup_submodules.sh
   |       |-- setup_tivaware.sh      # existing
   |       |-- setup_toolchain.sh     # proposed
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
   |   |   +-- .installation
   |   |-- toolchains/arm-none-eabi/ # proposed, complete distribution
   |   |   +-- .installation
   |   |-- cache/arm-none-eabi/      # proposed, verified archives
   |   |-- bin/
   |   |-- src/
   |   |-- build/
   |   |-- state/
   |   +-- venv/                    # optional Python environment
   +-- build/                       # firmware/verification artifacts

The scripts and nonsecret manifest are tracked in tools/. The SDK input
directory tracks its ignore policy or a project-owned placeholder; vendor installers
and the entire .tools/ tree are ignored. The installed SDK location is
fixed by Strategy A. The Arm installation and cache are independent,
ignored project-managed directories. The hardware layout remains proposed.

Version manifest
----------------

The existing ``tools/config/versions.env`` owns approved tool versions and
installer identity. FreeRTOS, nanopb and Unity remain pinned by Git
submodule gitlinks. Documentation Python packages remain specified by
docs/requirements.txt.

The TivaWare configuration uses ``TIVAWARE_VERSION``, ``TIVAWARE_ARCHIVE``
and ``TIVAWARE_SHA256``. The current release is 2.2.0.295 and installer
SW-TM4C-2.2.0.295.exe. Its maintained checksum is authoritative in
versions.env rather than duplicated here.

Proposed Arm manifest fields (illustrative placeholders, not executable
configuration)::

   ARM_TOOLCHAIN_VERSION=<approved-Arm-release>
   ARM_TOOLCHAIN_GCC_VERSION=<expected-GCC-full-version>

   ARM_TOOLCHAIN_ARCHIVE_X86_64=<official-linux-x86_64-archive>
   ARM_TOOLCHAIN_URL_X86_64=<official-HTTPS-distribution-URL>
   ARM_TOOLCHAIN_SHA256_X86_64=<approved-64-hex-digest>

   ARM_TOOLCHAIN_ARCHIVE_AARCH64=<official-linux-aarch64-archive>
   ARM_TOOLCHAIN_URL_AARCH64=<official-HTTPS-distribution-URL>
   ARM_TOOLCHAIN_SHA256_AARCH64=<approved-64-hex-digest>

Release identity and GCC-reported version are distinct fields. The
architecture-specific entries must refer to the same approved release
and bare-metal target, with independent SHA256 values. If necessary,
a reviewed host-specific expected GCC version can accompany each tuple.
Choose the exact release and verify its distributions against Arm's
official release information before enabling setup. No versions,
archive names, URLs or hashes are invented here.

Validate the required fields, basename syntax, HTTPS origin and digest
format before use; never derive the expected digest from the same
untrusted download. Use only trusted version-controlled configuration,
validate allowed values and treat untrusted metadata as data rather
than evaluating it as shell code. No credentials belong in configuration.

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
     - Existing
     - Install/check/clean the complete locally managed SDK.
   * - ``setup_toolchain.sh``
     - Proposed
     - Host detection, archive acquisition/cache verification and Arm toolchain install/check/clean/cache-clean.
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
dependencies. It delegates the SDK, Arm toolchain and future hardware tool lifecycle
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
     - GNU Make, managed Arm toolchain (or validated explicit build override), FreeRTOS, nanopb/generator and SDK.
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

.. list-table:: Existing TivaWare interface
   :header-rows: 1
   :widths: 24 46 30

   * - Operation
     - Responsibility
     - Make target
   * - --install
     - Validate installer and provision managed SDK.
     - setup-tivaware
   * - --check
     - Validate the managed SDK and its metadata.
     - check-tivaware
   * - --clean
     - Remove managed SDK and its marker only.
     - clean-tivaware

Inputs: manifest version, installer basename, approved SHA256 and the
manually supplied installer. Dependencies: Bash, checksum utility,
standard filesystem utilities and a verified compatible extractor.
The existing script selects 7z or 7zz and uses it to extract the supplied installer. Output: complete
SDK under .tools/sdk/tivaware/ plus a nonsecret marker.

Installation sequence
~~~~~~~~~~~~~~~~~~~~~

.. code-block:: text

   Resolve root, manifest and managed path
                     |
                     v
   Check installer and verify approved SHA256
                     |
                     v
   Matching valid managed SDK already installed?
          | yes                       | no
          v                           v
   Return success              Check extractor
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
no-op after archive presence and SHA256 validation. In the existing
implementation, --install checks the installer even if the SDK is
already installed; --check validates independently of the installer.
New extraction always validates the exact installer digest. Extract the
complete contents into a fresh staging directory inside the local
managed workspace, without executing the Windows installer. Check
that the extractor handles archive paths safely and normalize any
wrapper directory. Never publish partial output.

Do not overwrite an incompatible existing installation silently.
The existing script refuses any incompatible existing installation;
the developer must inspect or move it before a new installation.
The previous valid SDK is preserved on extraction/validation failures.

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
   +-- .installation

This is an operational subset, not the complete SDK listing. Verify all
headers and library paths needed by the selected configuration against
the actual installer; perform build/link verification separately.

Installation metadata and check
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Write the marker after validating the staged SDK, prior to publication.
It records nonsecret SDK version, verified installer digest and filename.

Illustrative marker schema::

   TIVAWARE_VERSION=2.2.0.295
   TIVAWARE_ARCHIVE=SW-TM4C-2.2.0.295.exe
   TIVAWARE_SHA256=<verified-digest>
   INSTALLED_AT=<UTC-timestamp>

Check compares its version/digest to the approved manifest and checks
the SDK structure. The marker records provenance, not cryptographic
integrity of every extracted file. The current --check operation does not need or rehash the original
installer.

External SDK override
~~~~~~~~~~~~~~~~~~~~~

An explicit TIVAWARE_DIR may select an external SDK for compilation.
The current --check validates only the fixed managed SDK. Validation
of explicit external SDK overrides is a distinct proposed build-level
check; it should report missing version/provenance evidence rather
than claiming a managed installation. Install and clean operate only
on the fixed managed path, never on the external override.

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

Arm GNU Toolchain lifecycle (proposed)
--------------------------------------

Script: ``tools/scripts/setup_toolchain.sh``. Follow the TivaWare
command-line convention and separation of install, check and clean.
Unlike the SDK installer, the Arm archive is acquired automatically
from the approved official Arm distribution server during explicit
setup and retained locally for reuse.

.. list-table:: Proposed interface
   :header-rows: 1
   :widths: 24 46 30

   * - Operation
     - Responsibility
     - Make target
   * - --install (default)
     - Detect host, select release, reuse/download and verify archive, install and validate.
     - setup-toolchain
   * - --check
     - Independently validate the installed managed toolchain; no download or writes.
     - check-toolchain
   * - --clean
     - Remove the installed managed distribution and its marker only.
     - clean-toolchain
   * - --clean-cache
     - Remove only the managed toolchain download cache.
     - clean-toolchain-cache
   * - -h, --help
     - Display supported operations without provisioning prerequisites.
     - Direct script invocation

Inputs, outputs and dependencies
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Inputs are the version manifest and detected operating system and host
architecture. Provisioning utilities include Bash, uname, sha256sum,
a compatible downloader (for example curl or wget), tar and the
decompressor appropriate to the approved archive. Check availability
and versions where needed, before performing each operation. A valid
cached archive does not require network access or an available
downloader. The installed compiler verification must not require a
downloader, extractor or cache.

.. list-table:: Managed paths
   :header-rows: 1
   :widths: 51 49

   * - Path
     - Responsibility
   * - ``tools/config/versions.env``
     - Tracked release and host-specific archive identity and digest.
   * - ``.tools/cache/arm-none-eabi/<release>/<host>/<archive>``
     - Cached approved distribution archives; ignored.
   * - ``.tools/toolchains/.arm-none-eabi.XXXXXX``
     - Temporary same-filesystem staging; remove on exit.
   * - ``.tools/toolchains/arm-none-eabi/``
     - Complete extracted toolchain (fixed publication path).
   * - ``.tools/toolchains/arm-none-eabi/.installation``
     - Local installation provenance and compatibility data.

The cache path convention and manifest variable names are proposed.
No environment-wide PATH adjustment, package installation or root
privileges are needed. The Makefile resolves the managed prefix.

Host and distribution selection
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 22 24 30 24

   * - Host OS
     - Host architecture
     - Distribution selected
     - Compiler target
   * - Linux
     - x86_64
     - Approved Linux x86_64 archive
     - arm-none-eabi
   * - Linux
     - aarch64
     - Approved Linux aarch64 archive
     - arm-none-eabi
   * - Other
     - Any
     - Unsupported; fail with diagnostic
     - Not applicable

Use ``uname -s`` and ``uname -m`` to identify the host, then select the
complete manifest tuple for that platform. A Linux host architecture
identifies the executable ABI of the compiler, not the MCU instruction
set. Reject unrecognized hosts or releases lacking a compatible
distribution. Do not substitute a Linux-target cross compiler
(e.g. aarch64-none-linux-gnu) for the bare-metal target.

Installation sequence
~~~~~~~~~~~~~~~~~~~~~

.. code-block:: text

   Resolve root / validate manifest / detect host
                      |
                      v
   Matching valid managed toolchain already installed?
            | yes                    | no
            v                        v
       Return success        Existing incompatible tree?
                              | yes             | no
                              v                 v
                        Fail, preserve it   Check cache and tools
                                                    |
                                                    v
                                          Valid cached archive?
                                           | yes          | no
                                           |              v
                                           |       Download to temporary file
                                           |              |
                                           |       Verify SHA256; publish cache
                                           +--------------+
                                                          |
                                                          v
                                            Verify archive before extraction
                                                          |
                                                          v
                                            Extract complete distribution
                                                          |
                                                          v
                                            Validate structure/version/target
                                                          |
                                                          v
                                            Write .installation and publish
                                                          |
                                                          v
                                            Verify installed tree / success

The fast path validates metadata, structure, host, version and target
before making any network or filesystem changes. A matching valid
installation returns success even if the archive cache is absent.
If an incompatible or unverified installation occupies the managed
path, stop without overwriting it; the developer can inspect or move
it, or explicitly clean the managed installation before reprovisioning.
This follows the current TivaWare no-silent-replacement approach.

Download and cache management
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Select the approved HTTPS URL and exact filename from the host-specific
manifest tuple, restrict the download to approved official Arm
distribution origins (including reviewed redirects), and fail on
HTTP, TLS or transfer errors. The script does not use arbitrary URLs
or unverified mirrors, or disable TLS checks.

If the selected cache entry is valid, reuse it. Check its SHA256 against
the pre-approved digest. If the entry is invalid, report the mismatch
and reacquire through explicit setup; do not extract the invalid file.
Download to a distinct temporary file in the cache directory and verify
its full SHA256 before atomically publishing it under the expected name.
On failure, remove only files produced by the failed operation and
leave any installed compiler untouched. Do not interpret file existence
alone as successful acquisition.

Before extraction, revalidate the selected archive's identity and
checksum. Keep the verified archive after successful installation or
an extraction failure, independently of the installed distribution.

Extraction and validation
~~~~~~~~~~~~~~~~~~~~~~~~~

Extract into a fresh safe temporary directory on the same filesystem
as the installation. Reject traversal, absolute paths, unsafe links
or other entries capable of writing outside staging. Preserve the
vendor distribution and normalize the expected top-level wrapper so
the fixed managed root has the correct layout. Never execute compiler
binaries until the archive integrity and extracted path safety have
been validated.

At minimum validate these required executable and runtime resources
(the precise distribution layout is determined by the selected release)::

   .tools/toolchains/arm-none-eabi/
   |-- bin/
   |   |-- arm-none-eabi-gcc
   |   |-- arm-none-eabi-g++
   |   |-- arm-none-eabi-as
   |   |-- arm-none-eabi-ld
   |   |-- arm-none-eabi-ar
   |   |-- arm-none-eabi-objcopy
   |   +-- arm-none-eabi-size
   |-- arm-none-eabi/          # target headers and libraries
   |-- lib/                    # compiler/runtime resources
   +-- .installation

Check readable/executable files using the selected prefix and not
program names found on PATH. Verify the executable runs on the detected
host. Compare the output of ``arm-none-eabi-gcc -dumpfullversion`` (or
a reviewed compatible version query) with the approved expected GCC
version. Verify ``arm-none-eabi-gcc -dumpmachine`` equals
``arm-none-eabi``. Validate the selected Cortex-M4F Thumb hard-float
multilib and required linker/runtime resources with the firmware
architecture flags (-mcpu=cortex-m4, -mthumb, -mfpu=fpv4-sp-d16,
-mfloat-abi=hard); inspect the selected library and specs paths
(e.g. libgcc.a, libc.a, nosys.specs) rather than only library names.
Do not hide a missing runtime behind a system-installed compiler.
Full compile/link smoke testing belongs in verification.

Installation metadata and independent check
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Write the local marker only after staging validation. It records the
approved distribution and actual validated compiler identity. Example
schema (placeholders intentionally omitted from runnable configuration)::

   ARM_TOOLCHAIN_VERSION=<approved-release>
   ARM_TOOLCHAIN_HOST_OS=Linux
   ARM_TOOLCHAIN_HOST_ARCH=<detected-architecture>
   ARM_TOOLCHAIN_ARCHIVE=<approved-basename>
   ARM_TOOLCHAIN_SHA256=<verified-digest>
   ARM_TOOLCHAIN_GCC_VERSION=<verified-GCC-version>
   ARM_TOOLCHAIN_TARGET=arm-none-eabi
   INSTALLED_AT=<UTC-timestamp>

The marker is produced by the installer, not manually supplied or
executed. Publish the validated staged directory only when the fixed
installation path is absent, and use an atomic same-filesystem move.
Run final validation using the published prefix; if it fails, report
failure and remove or quarantine only the new invalid installation
created by this operation. Serialize concurrent install/clean/cache
mutations using a lock outside the paths being deleted.

``--check`` reads the current manifest and installation marker, detects
the host, rechecks the executable resources and compiler version/target
and validates the selected runtime. Independent check is a read-only
operation; it neither installs nor downloads, and it works after cache
removal. The marker records archive provenance, not an integrity hash of
each installed file. If the metadata or actual compiler disagrees with
the manifest, return a nonzero status with the mismatched field.

External compiler override
~~~~~~~~~~~~~~~~~~~~~~~~~~

The Makefile may explicitly override TOOLCHAIN to select a different
compiler prefix. The lifecycle script manages only the fixed local
installation, not an external compiler selected by the developer.
The normal firmware build validates the chosen prefix against its
compatibility policy separately; the managed check never claims an
external compiler is a validated managed distribution.

Cleanup and failure handling
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

--clean removes only the fixed extracted toolchain and its metadata;
--clean-cache removes only the dedicated Arm archive cache. Both are
idempotent if their respective target path is absent. Reject symbolic
links or unsafe/unexpected destinations and do not remove other tools,
TivaWare, system compilers, submodules or build output. Neither clean
operation requires a functioning compiler or network access. Refuse
root execution for provisioning and destructive operations.

Use strict shell error handling, temporary-file cleanup and actionable
diagnostics identifying unsupported hosts, missing configuration or
utilities, invalid cached/archive hashes, failed transfers, unsafe paths,
missing toolchain resources and incompatible compiler versions/targets.
A failed operation never reports success, publishes a partial
installation, or modifies the existing valid installation.

Requirements: ENV-ARM-001 through ENV-ARM-020, ENV-GEN-002 through
ENV-GEN-012, ENV-TOOL-002, BUILD-FW-012, BUILD-OP-009/010.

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

#. Preserve the implemented TivaWare manifest, SDK lifecycle and Makefile
   targets; verify them against their requirements.
#. Approve the Arm release and per-host archive identities and checksums.
#. Implement and verify setup_toolchain.sh install/check/clean/clean-cache
   modes and reuse shared helpers where practical.
#. Add Makefile toolchain targets and managed executable prefix; resolve
   bootstrap dependencies before fresh-checkout testing.
#. Implement submodule lifecycle and aggregate environment orchestration.
#. Select hardware tool versions, provisioning strategies and board configuration.
#. Implement future hardware tool scripts and public hardware targets.

Detailed verification procedures and evidence belong in
docs/verification/, not in this design document.
