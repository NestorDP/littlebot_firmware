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
``80ef1331864f9325fc5f2d1f484aa3c932e92b62`` contains the TivaWare and Arm toolchain installers,
version manifest and Makefile lifecycle targets. The lm4flash installer,
aggregate environment and OpenOCD integration below are proposed.
Repository layout follows ADR-016.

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
   |       |-- setup_toolchain.sh     # existing
   |       |-- setup_lm4flash.sh      # proposed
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
   |   |-- toolchains/arm-none-eabi/ # existing, complete distribution
   |   |   +-- .installation
   |   |-- downloads/
   |   |   |-- arm-gnu/             # existing archive cache
   |   |   +-- lm4flash/            # proposed source cache
   |   |-- bin/
   |   |   +-- lm4flash             # proposed native executable
   |   |-- metadata/
   |   |   +-- lm4flash.installation # proposed metadata
   |   |-- src/
   |   |-- build/
   |   |-- state/
   |   +-- venv/                    # optional Python environment
   +-- build/                       # firmware/verification artifacts

The scripts and nonsecret manifest are tracked in tools/. The SDK input
directory tracks its ignore policy or a project-owned placeholder; vendor installers
and the entire .tools/ tree are ignored. The installed SDK location is
fixed by Strategy A. The Arm installation and cache are independent,
ignored project-managed directories. The lm4flash source cache, native
binary and metadata are proposed.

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

The existing Arm manifest uses ``ARM_GNU_VERSION`` (14.3.rel1),
``ARM_GNU_GCC_VERSION`` (14.3.1), ``ARM_GNU_TARGET`` (arm-none-eabi),
``ARM_GNU_BASE_URL`` and the host-specific ``ARM_GNU_ARCHIVE_X86_64``,
``ARM_GNU_URL_X86_64``, ``ARM_GNU_SHA256_X86_64`` and corresponding
AARCH64 entries. The manifest is authoritative for URLs and digests.

Proposed lm4flash fields (illustrative; not runnable configuration)::

   LM4FLASH_REPOSITORY="https://github.com/utzig/lm4tools.git"
   LM4FLASH_REVISION="<approved-full-commit-id>"

Pin a reviewed immutable commit, not a branch or mutable tag. The
upstream repository is the lm4tools project, of which lm4flash is one
component. The chosen commit is intentionally unspecified until reviewed.
If an expected tool-reported version is recorded, keep it separate from
the source revision; a version banner alone does not prove commit identity.
Source commit verification binds the build input to the recorded Git
object, not to a separate independently authenticated signature.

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
     - Existing
     - Host detection, archive acquisition/cache verification and Arm toolchain install/check/clean/cache-clean.
   * - ``setup_submodules.sh``
     - Proposed
     - Initialize and validate pinned source dependencies.
   * - ``environment.sh``
     - Proposed
     - Coordinate setup and read-only environment checks by profile.
   * - ``setup_lm4flash.sh``
     - Proposed
     - Acquire and verify pinned source; build, install, check and clean the native tool and its independent source cache.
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
     - Native lm4flash build/runtime prerequisites and OpenOCD when implemented; no USB hardware required for setup/check.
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

Arm GNU Toolchain lifecycle
---------------------------

Script: ``tools/scripts/setup_toolchain.sh``. Follow the TivaWare
command-line convention and separation of install, check and clean.
Unlike the SDK installer, the Arm archive is acquired automatically
from the approved official Arm distribution server during explicit
setup and retained locally for reuse.

.. list-table:: Existing Arm lifecycle interface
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
   * - ``.tools/downloads/arm-gnu/<archive>``
     - Existing cached approved distribution archives; ignored.
   * - ``.tools/toolchains/.arm-gnu.XXXXXX``
     - Temporary same-filesystem staging; remove on exit.
   * - ``.tools/toolchains/arm-none-eabi/``
     - Complete extracted toolchain (fixed publication path).
   * - ``.tools/toolchains/arm-none-eabi/.installation``
     - Local installation provenance and compatibility data.

The cache path and manifest variable names reflect the implementation.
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

   ARM_GNU_VERSION=14.3.rel1
   ARM_GNU_GCC_VERSION=14.3.1
   ARM_GNU_TARGET=arm-none-eabi
   HOST_OS=Linux
   HOST_ARCH=<detected-architecture>
   ARCHIVE=<approved-basename>
   SHA256=<verified-digest>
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

The Makefile may explicitly override CROSS_COMPILE or TOOLCHAIN_DIR
to select a different compiler prefix. The lifecycle script manages only the fixed local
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

The lifecycle exists in the reviewed script. The current checks verify
required executables, metadata, GCC version, target and release banner.
Runtime/multilib resource checks, serialized mutation, stricter archive
path auditing and post-publication rollback described above are target
design enhancements, not verified implementation claims.

Requirements: ENV-ARM-001 through ENV-ARM-020, ENV-GEN-002 through
ENV-GEN-012, ENV-TOOL-002, BUILD-FW-012, BUILD-OP-009/010.

lm4flash lifecycle (proposed)
-----------------------------

Script: ``tools/scripts/setup_lm4flash.sh``. The script follows the
TivaWare and Arm toolchain lifecycle convention but builds the utility
natively from pinned upstream source. The official upstream repository
is https://github.com/utzig/lm4tools; the lm4flash-specific Makefile uses
the host C compiler and pkg-config to obtain libusb-1.0 flags.
Select and review a full commit in versions.env before implementation;
the currently reviewed upstream command behavior is not a source pin.

.. list-table:: Proposed command-line interface
   :header-rows: 1
   :widths: 24 46 30

   * - Operation
     - Responsibility
     - Make target
   * - --install (default)
     - Detect host; verify/reuse source; build, validate and install.
     - setup-lm4flash
   * - --check
     - Read-only installed executable and dependency validation.
     - check-lm4flash
   * - --clean
     - Remove managed executable and corresponding metadata only.
     - clean-lm4flash
   * - --clean-cache
     - Remove dedicated lm4flash source cache only.
     - clean-lm4flash-cache
   * - -h, --help
     - Display supported operations without provisioning prerequisites.
     - Direct script invocation

Inputs, outputs and dependencies
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. list-table::
   :header-rows: 1
   :widths: 50 50

   * - Input or path
     - Responsibility
   * - ``tools/config/versions.env``
     - Approved upstream repository URL and exact full commit.
   * - ``HOST_CC``
     - Native compiler selector (default gcc); never the firmware compiler prefix.
   * - ``.tools/downloads/lm4flash/lm4tools.git/``
     - Proposed dedicated bare Git object cache of approved source revisions.
   * - ``.tools/build/.lm4flash.XXXXXX/``
     - Fresh temporary build tree; discarded after use.
   * - ``.tools/bin/lm4flash``
     - Final installed host executable.
   * - ``.tools/metadata/lm4flash.installation``
     - Provenance, compatibility and installed executable SHA256.
   * - ``.tools/state/lm4flash.lock``
     - Proposed synchronization location outside executable and source cache.

The initial host policy is Linux x86_64 and aarch64.
Build prerequisites: Bash, Git, GNU Make, native C compiler/linker,
pkg-config, libusb-1.0 development headers and link libraries,
sha256sum and standard filesystem utilities. Ubuntu/Debian package
names may be documented in getting_started/; do not automatically
install them. Verify ``pkg-config --exists libusb-1.0`` and the native
compile/link capability when building. A successful pkg-config query
alone does not prove that the selected compiler can link the native
library. Verify the selected compiler is native and rejects inadvertent
cross-compiler selection. The installer does not use the Arm compiler,
TivaWare or initialized firmware submodules.

Independent check needs neither Git, GNU Make, a compiler nor the
libusb development headers. It requires only the installed binary,
its runtime dependencies, metadata, manifest and appropriate read-only
validation utilities. Hardware access is not a prerequisite.

Host detection and source selection
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Use uname -s and uname -m for host detection. Reject unsupported systems
or architectures. The pinned revision is shared between the two
supported Linux hosts, while the generated executable is host-specific.
Record the host architecture and OS in metadata; an installation
copied from a different host must not pass validation.

Validate the manifest URL against the approved upstream and the full
commit format before acquisition. Do not clone an arbitrary repository,
follow a moving branch for reproducibility, or use a short ambiguous
revision. Explicit setup may use network access only to obtain the
approved source. Check and cleanup never acquire source.

Installation sequence
~~~~~~~~~~~~~~~~~~~~~

.. code-block:: text

   Resolve managed paths / load manifest / detect host
                           |
                           v
   Matching valid binary + metadata already installed?
            | yes                       | no
            v                           v
       Return success          Existing incompatible files?
                                | yes              | no
                                v                  v
                          Fail; preserve      Check build tools and libusb
                                                    |
                                                    v
                                          Valid pinned source cached?
                                            | yes          | no
                                            |              v
                                            |        Fetch approved upstream
                                            +--------------+
                                                           |
                                                           v
                                            Verify exact commit and tree
                                                           |
                                                           v
                                            Export into temporary build tree
                                                           |
                                                           v
                                            Compile with native HOST_CC
                                                           |
                                                           v
                                            Validate binary / runtime / -V
                                                           |
                                                           v
                                            Stage metadata and publish
                                                           |
                                                           v
                                            Independent final check

The idempotent fast path checks the installed binary, provenance and
runtime before checking build prerequisites. It succeeds without source
cache or network when the matching installation is usable. If an existing
executable or metadata is incompatible or incomplete, stop and report the
required explicit cleanup or inspection; do not overwrite it silently.

Source cache and revision verification
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Use a dedicated managed Git object cache. At acquisition, initialize a
bare repository or fetch into the dedicated cache using the approved
remote. Verify the configured remote, exact full commit identity and
presence of the required lm4flash source/Makefile. Validate relevant
Git objects and reject incomplete or corrupt cached content. When the
approved commit and required tree are valid locally, reuse them without
fetching. If cache is absent or invalid, acquire/repair only during
explicit install; do not allow a failed fetch to invalidate an existing
executable or a valid prior cache. No user-owned checkout is modified.

Export only the verified commit tree into a fresh temporary build
directory. For example git archive of the verified commit avoids
untracked and locally modified checkout content. Ensure the build input
really contains required sources and any approved pinned dependencies.
Reject archive/path escapes and unexpected symbolic links. Do not
execute any unreviewed source revision.

Native compilation
~~~~~~~~~~~~~~~~~~

Use the upstream lm4flash subdirectory, not the whole lm4tools project.
After exporting the verified source, an illustrative command is::

   make -C "<temporary-source-tree>/lm4flash" CC="<native-compiler>" release

Confirm the target name and command at the pinned revision. The native
link must resolve libusb-1.0; do not inherit firmware CFLAGS or use
arm-none-eabi-gcc. Stage only the resulting lm4flash executable and
locally generated metadata, not other lm4tools binaries. Do not use an
upstream system-wide install target or sudo. The cached Git objects
remain unchanged by compilation. A build failure leaves no published
partial executable.

Executable and runtime validation
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Validate the candidate is a regular, executable native binary in its
expected location. Verify its host executable format and required
runtime library resolution (for a trusted native Linux binary, inspect
dynamic dependencies and reject missing libraries). libusb is a runtime
dependency for the normal dynamic build; do not require one particular
filename if the chosen link policy is different. Record the actual
compiler identity at build time; it need not be present during check.

The inspected upstream source implements a hardware-independent
version operation (-V) and help (-h) prior to USB initialization. Use
the approved revision's non-programming version operation to confirm
the executable runs and returns success without a device. Do not
invoke lm4flash with a firmware image during setup/check. The lowercase
-v option enables verification during actual programming; it is not
the version query. Reconfirm the option behavior at pin approval.

Installation metadata and independent verification
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Use an independent metadata file rather than writing into the shared
bin directory. Example schema (illustrative)::

   LM4FLASH_REPOSITORY=https://github.com/utzig/lm4tools.git
   LM4FLASH_REVISION=<approved-full-commit>
   HOST_OS=Linux
   HOST_ARCH=<detected-host-architecture>
   HOST_CC=<native-compiler-identity>
   LM4FLASH_VERSION=<reported-version>
   EXECUTABLE_SHA256=<verified-executable-digest>
   INSTALLED_AT=<UTC-timestamp>

Treat metadata as data, not a script. Record the executable digest
after candidate validation; compare with the actual installed file
during independent verification. The metadata describes provenance
but is not a cryptographic signature of the build process.

Stage the executable and metadata on the destination filesystem,
serialize concurrent mutations using a fixed lock outside the managed
paths, verify neither final pathname already exists, and publish using
safe atomic moves without replacing existing files. Because executable
and metadata are separate files, the pair is considered valid only
after both are published and checked. On failure or interruption,
clean up only files created by the current operation; do not remove
an earlier installation. A power-loss partial pair is invalid and
requires explicit cleanup. A read-only check must not create missing
locks, directories, caches or metadata.

--check validates manifest identity, host, recorded commit, executable
SHA256, regular executable status and runtime resolution, then runs
the hardware-independent version query. It requires neither source
cache, network, compiler nor USB device. If tool-reported version
differs from the metadata or any required runtime library is missing,
return a failing diagnostic. Checking the locally recorded commit and
digest is a provenance consistency check, not a reconstruction of
source-to-binary proof.

Cleanup and failure handling
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

--clean removes only .tools/bin/lm4flash and its metadata; preserve all
other executables, installed SDKs, compilers and source cache. --clean-cache
removes only the dedicated .tools/downloads/lm4flash/ tree; preserve
the executable and metadata. Both operations are independently
idempotent. Resolve the fixed repository-owned destinations, reject
unsafe paths and symlink traversal, and do not recursively delete
the shared .tools/bin, metadata or downloads directories.

Diagnostic cases include missing manifest entries, unsupported host,
missing native build utilities or libusb development files, invalid
revision/cache, acquisition error, build/link failure, wrong-host
binary, missing runtime library, incompatible existing installation,
wrong executable digest and unsafe cleanup paths. Return nonzero on
failure; never report a partial installation as successful.

Programming and USB permissions
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The installer does not enumerate USB devices or program the board.
The explicit Makefile flash target owns the invocation of the selected
firmware BIN, validated lm4flash binary and optional serial selector.
Separate developer instructions may describe host USB permission
configuration; do not copy udev rules, run sudo, change device nodes
or grant global access automatically. A device-access failure during
flash is reported separately from a valid tool installation.
Hardware-independent verification is not evidence of a successful
flash to a physical target.

Requirements: ENV-LM4-001 through ENV-LM4-024, ENV-GEN-001 through
ENV-GEN-012, ENV-TOOL-010, BUILD-OP-007/008/011,
BUILD-HW-001/002/004. Detailed tests and evidence belong in
docs/verification/.

Future hardware-tool scripts
----------------------------

setup_openocd.sh
~~~~~~~~~~~~~~~~

Install mode resolves an approved OpenOCD release/source revision or
validates a supported host-provided installation, depending on the
chosen provisioning strategy. Preserve required configuration and
resource files, not simply the executable. Check mode validates version
and board/adapter configuration without connecting hardware.
The script does not start a debug server or change permissions.

The future OpenOCD script uses reviewed versions, local installation,
safe staging and clear provenance. Explicit external-tool overrides may be checked
but are outside installation/cleanup ownership. Makefile hardware
targets perform opted-in device operations separately.

Requirements: ENV-TOOL-011, ENV-GEN-002 through ENV-GEN-012,
BUILD-HW-001/003/004.

Implementation sequence
-----------------------

#. Preserve and verify the existing TivaWare and Arm toolchain
   lifecycle scripts, manifest and Makefile targets.
#. Review and approve the immutable lm4tools revision and the native
   build/runtime prerequisites for Linux x86_64 and aarch64.
#. Implement and verify setup_lm4flash.sh install/check/clean/clean-cache,
   using the dedicated source cache, temporary native build and metadata.
#. Add lifecycle targets to make/dependencies.mk and resolve bootstrap
   dependencies on a fresh checkout.
#. Add explicit flash target, document USB permission setup separately
   and perform physical-device programming verification.
#. Implement submodule lifecycle and aggregate environment orchestration.
#. Select the future OpenOCD version, provisioning strategy and board
   configuration; implement and verify its lifecycle separately.

Detailed verification procedures and evidence belong in
docs/verification/, not in this design document.
