.. _makefile_design:

Makefile Design
===============

:Project: Littlebot Firmware
:Status: Existing baseline and proposed extension

Purpose
-------

The root ``Makefile`` is the orchestration entry point for firmware
compilation and engineering workflows. It owns configuration, build rules,
dependency ordering and the public command interface. Shell scripts own
environment provisioning and installation state.

Requirements: :ref:`build_tools_requirements`.
Script design: :ref:`tools_scripts_design`.

The reference baseline is the ``build_tools`` branch at commit
``80ef1331864f9325fc5f2d1f484aa3c932e92b62``.
The following sections distinguish existing targets from proposed work.
Source inspection does not establish verified conformity.

Architecture
------------

.. code-block:: text

   Developer / CI
         |
         v
   GNU Make (root Makefile)
         |
         +-- Firmware build ---- ARM GCC / linker / objcopy / size
         |          +----------- FreeRTOS / nanopb / TivaWare
         +-- Host verification - native GCC / Unity / mocks / gcovr
         +-- Code quality ------ clang-format / Bear / clang-tidy
         +-- Documentation ----- Doxygen XML / Sphinx HTML
         +-- Environment ------- tools/scripts/ (TivaWare and ARM existing; lm4flash proposed)
         |          +----------- tools/config/versions.env
         |          +----------- .tools/ (managed installations)
         +-- Hardware tools ---- lm4flash / OpenOCD (proposed)

Existing Makefile organization
------------------------------

.. list-table::
   :header-rows: 1
   :widths: 32 68

   * - Section
     - Responsibility
   * - Default target and dependencies
     - Selects all, defines FreeRTOS/nanopb paths and includes nanopb's extra/nanopb.mk.
   * - Toolchain and development tools
     - Defines ARM compiler/binutils, native compiler, quality tools, coverage tools and documentation generators.
   * - Host test and coverage configuration
     - Configures Unity, mock headers, compiler diagnostics, sanitizers, instrumentation, filters and thresholds.
   * - Firmware configuration
     - Selects build type, device, architecture, include paths, diagnostics, linker and output paths.
   * - Protocol generation and source discovery
     - Defines generated and discovered project sources and FreeRTOS, nanopb, TivaWare source groups.
   * - Object mapping and dependency rules
     - Maps source groups to dedicated object paths, links native tests and consumes generated .d files.
   * - Public targets
     - Coordinates compilation, quality checks, tests, coverage, documentation and cleanup.
   * - Help
     - Summarizes available commands and configuration variables.

Configuration
-------------

.. list-table::
   :header-rows: 1
   :widths: 34 29 37

   * - Variable
     - Current default
     - Purpose
   * - ``BUILD_TYPE``
     - release
     - Release (-O2) or debug (-Og -g3, DEBUG).
   * - ``STRICT``
     - 0
     - Adds -Werror when set to 1.
   * - ``CROSS_COMPILE``
     - $(TOOLCHAIN_BIN_DIR)/arm-none-eabi-
     - Existing managed cross-toolchain executable prefix; explicit overrides remain supported.
   * - ``FREERTOS_DIR``, ``NANOPB_DIR``
     - third_party/FreeRTOS, third_party/nanopb
     - External source locations.
   * - ``FREERTOS_HEAP``
     - heap_2
     - Selects memory-management implementation.
   * - ``TIVAWARE_DIR``
     - .tools/sdk/tivaware
     - Existing managed SDK default; explicit SDK override remains supported.
   * - ``HOST_CC``, ``TEST_SANITIZE``
     - gcc, 1
     - Native compiler and sanitizers.
   * - ``TEST_COVERAGE``, ``COVERAGE_COMPONENT``
     - 0, all
     - Coverage instrumentation and component.
   * - ``COVERAGE_LINE_MIN``, ``COVERAGE_BRANCH_MIN``
     - 85% for motor, encoder and motor-driver; 80% otherwise
     - Current defaults; verification owns acceptance policy.
   * - ``CLANG_FORMAT``, ``CLANG_TIDY``, ``BEAR``
     - clang-format, clang-tidy, bear
     - Quality tool selection.
   * - ``GCOV``, ``GCOVR``
     - gcov, gcovr
     - Coverage tools.
   * - ``DOXYGEN``, ``SPHINX_BUILD``, ``SPHINX_FLAGS``
     - doxygen, sphinx-build, empty
     - Documentation tools and flags.
   * - ``FILE``, ``TIDY_FLAGS``, ``BROWSER``
     - Selected file, empty, xdg-open
     - Per-file actions, analysis flags and report browser.
   * - ``TOOLCHAIN_DIR``
     - .tools/toolchains/arm-none-eabi
     - Existing managed root for the cross-compiler; explicit build override remains supported.
   * - Arm download cache
     - .tools/downloads/arm-gnu
     - Existing fixed script-managed archive cache.
   * - ``LM4FLASH`` (proposed)
     - .tools/bin/lm4flash
     - Managed host executable; explicit external executable override subject to compatibility checks.
   * - ``LM4FLASH_SERIAL`` (proposed)
     - Unset
     - Optional explicit device serial selector for firmware programming.
   * - ``ENV_PROFILE`` (proposed)
     - all
     - Selected development environment scope.
   * - ``OPENOCD`` (proposed)
     - Validated executable
     - Hardware debug tool selection.

The tool manifest owns approved installation versions and installer
digest; the Makefile consumes these settings rather than duplicating
version policy. Preserve explicit external SDK overrides.

Firmware build pipeline
-----------------------

The current target is TM4C123GH6PM (Cortex-M4, Thumb, FPv4-SP-D16,
hard-float, little-endian). The build uses C11, per-function/data
sections and linker garbage collection. It links with
``tm4c123gh6pm.lds``, TivaWare driverlib and the target runtime.

.. code-block:: text

   .proto files ---- nanopb generator ---- .pb.c / .pb.h
                                                  |
   project C files ------------------------------>| project / generated .o
   FreeRTOS C files ------------------------------| freertos .o
   nanopb runtime --------------------------------| nanopb .o
   TivaWare uartstdio.c --------------------------| tivaware .o
                                                  v
                                 link + driverlib + runtime
                                         |              |
                                     image.elf       image.map
                                         |
                                       objcopy
                                         |
                                     image.bin

.. code-block:: text

   build/
   |-- release/
   |   |-- project/
   |   |-- generated/
   |   |-- freertos/
   |   |-- nanopb/
   |   |-- tivaware/
   |   |-- image.elf
   |   |-- image.bin
   |   +-- image.map
   |-- debug/                  # same layout
   |-- tests/
   |   |-- obj/
   |   +-- bin/
   +-- coverage/<component>/
       |-- obj/
       |-- bin/
       +-- reports/

The existing generator produces ``src/*.pb.c`` and ``src/*.pb.h`` from
``src/*.proto``. Grouped target rules model matching outputs and compiler
dependency files support incremental compilation.

.. list-table:: Existing firmware targets
   :header-rows: 1
   :widths: 34 66

   * - Target
     - Responsibility
   * - ``all`` (default), ``make``
     - Build BIN and display image size.
   * - ``debug``, ``release``
     - Invoke the selected configuration.
   * - ``rebuild``, ``debug_rebuild``
     - Sequential cleanup and rebuild.
   * - ``proto``
     - Generate protocol-buffer C and header outputs.
   * - ``size``
     - Build ELF if needed and report its size.

Requirements: BUILD-FW-001 through BUILD-FW-012, ENV-TOOL-001/002/005,
ENV-SUB-003, ENV-TIVA-014/016.

Host verification and coverage
------------------------------

Native GCC compiles selected production sources with Unity, controlled
hardware mocks and fixtures. The build does not link the ARM driver
library or execute firmware on the board. The current host compiler
includes the TivaWare SDK path, so a completely SDK-independent host
workflow requires separate assessment. Encoder profile variants use
host-only defines.

.. list-table:: Existing host-test targets
   :header-rows: 1
   :widths: 40 60

   * - Target
     - Responsibility
   * - ``test``, ``test-build``, ``test-run``
     - Build and execute selected native tests, summarizing failures.
   * - ``test-file FILE=...``
     - Execute a discovered test source.
   * - ``test-serial``, ``test-pwm``
     - Serial and PWM component tests.
   * - ``test-motor``, ``test-motor-driver``, ``test-encoder``
     - Backend, motor interface and encoder tests.
   * - ``test-motor-pwm``, ``test-motor-encoder``
     - Integration tests.
   * - ``test-mock-tivaware``, ``test-mock-qei``, ``test-mock-pwm-dependency``
     - Mock self-tests.
   * - ``test-clean``, ``test-rebuild``
     - Clean or rebuild native test artifacts.

Coverage uses distinct component directories, enables coverage
instrumentation, disables sanitizers and removes stale .gcda data.

.. list-table:: Existing coverage targets
   :header-rows: 1
   :widths: 40 60

   * - Target
     - Responsibility
   * - ``coverage``
     - Clean, build/run, report and enforce thresholds.
   * - ``coverage-serial``, ``coverage-pwm``, ``coverage-motor``, ``coverage-encoder``, ``coverage-motor-driver``
     - Selected component coverage.
   * - ``coverage-build``, ``coverage-run``
     - Build and execute instrumented tests.
   * - ``coverage-report``, ``coverage-check``
     - Generate HTML/XML and enforce thresholds.
   * - ``coverage-view``, ``coverage-clean``, ``coverage-clean-all``
     - View or remove coverage outputs.

Requirements: BUILD-TEST-001 through BUILD-TEST-005,
BUILD-COV-001 through BUILD-COV-004, ENV-TOOL-003/007, ENV-SUB-001/002/003.

Code quality
------------

.. list-table:: Existing targets
   :header-rows: 1
   :widths: 42 58

   * - Target
     - Responsibility
   * - ``format``, ``format-file FILE=...``
     - Format selected source files.
   * - ``format-check``, ``format-check-file FILE=...``
     - Check formatting without modification.
   * - ``compile-db``
     - Remove firmware objects and use Bear to generate compile_commands.json.
   * - ``tidy-config``, ``tidy``, ``tidy-file FILE=...``
     - Validate configuration and analyze selected firmware sources using the compilation database and ARM context.
   * - ``check``
     - Sequential format-check, tidy-config, strict compile-db, tidy and test.

Requirements: BUILD-QUAL-001 through BUILD-QUAL-004, ENV-TOOL-006.

Documentation
-------------

Doxygen reads ``docs/Doxyfile`` and creates HTML and XML under ``docs/html/``
and ``docs/xml/``. Sphinx uses ``docs/conf.py`` and Doxygen XML, generating
HTML under ``docs/_build/html/``.

.. list-table:: Existing targets
   :header-rows: 1
   :widths: 43 57

   * - Target
     - Responsibility
   * - ``docs``, ``docs-sphinx``
     - Generate Doxygen then Sphinx HTML.
   * - ``docs-doxygen``
     - Generate Doxygen documentation.
   * - ``docs-check``
     - Invoke Sphinx with -W --keep-going.
   * - ``docs-view``, ``docs-sphinx-view``, ``docs-doxygen-view``
     - Generate and open documentation.
   * - ``docs-clean``, ``docs-sphinx-clean``, ``docs-doxygen-clean``
     - Remove generated outputs.

Requirements: BUILD-DOC-001 through BUILD-DOC-004, ENV-TOOL-008/012.

Environment management
----------------------

Make delegates the lifecycle operations to scripts. Setup is explicitly
requested. An ordinary build can check prerequisites but never install
dependencies implicitly. The TivaWare and Arm toolchain lifecycle targets
already reside in ``make/dependencies.mk``. Add the lm4flash targets to
that fragment. Aggregate environment management remains proposed.

.. list-table::
   :header-rows: 1
   :widths: 31 47 22

   * - Command
     - Responsibility
     - Status
   * - ``make setup-tivaware``
     - Validate and install the complete local SDK.
     - Existing
   * - ``make check-tivaware``
     - Read-only managed SDK validation.
     - Existing
   * - ``make clean-tivaware``
     - Remove managed extracted SDK and metadata only.
     - Existing
   * - ``make setup-toolchain``
     - Download or reuse a verified archive and install the managed Arm toolchain.
     - Existing
   * - ``make check-toolchain``
     - Verify the installed managed toolchain without network or cache.
     - Existing
   * - ``make clean-toolchain``
     - Remove the extracted managed toolchain and metadata only; preserve cached archives.
     - Existing
   * - ``make clean-toolchain-cache``
     - Remove the toolchain download cache only; preserve the installed compiler.
     - Existing
   * - ``make setup-lm4flash``
     - Fetch/reuse pinned upstream source and build/install the native executable.
     - Proposed
   * - ``make check-lm4flash``
     - Verify the managed executable and runtime dependencies without hardware.
     - Proposed
   * - ``make clean-lm4flash``
     - Remove managed executable and metadata; preserve cached source.
     - Proposed
   * - ``make clean-lm4flash-cache``
     - Remove only cached upstream source; preserve installed executable.
     - Proposed
   * - ``make setup``
     - Provision configured project-local dependencies and check host prerequisites.
     - Proposed
   * - ``make check-environment``
     - Read-only check of selected environment profile.
     - Proposed
   * - ``make clean``
     - Remove selected firmware compilation artifacts.
     - Existing
   * - ``make``
     - Compile firmware.
     - Existing

Illustrative delegation (TivaWare and Arm commands are existing;
lm4flash and aggregate environment entries are proposed, not a patch)::

   setup:
       bash tools/scripts/environment.sh setup "$(ENV_PROFILE)"
   check-environment:
       bash tools/scripts/environment.sh check "$(ENV_PROFILE)"
   setup-tivaware:
       bash tools/scripts/setup_tivaware.sh --install
   check-tivaware:
       bash tools/scripts/setup_tivaware.sh --check
   clean-tivaware:
       bash tools/scripts/setup_tivaware.sh --clean
   setup-toolchain:
       bash tools/scripts/setup_toolchain.sh --install
   check-toolchain:
       bash tools/scripts/setup_toolchain.sh --check
   clean-toolchain:
       bash tools/scripts/setup_toolchain.sh --clean
   clean-toolchain-cache:
       bash tools/scripts/setup_toolchain.sh --clean-cache
   setup-lm4flash:
       bash tools/scripts/setup_lm4flash.sh --install
   check-lm4flash:
       bash tools/scripts/setup_lm4flash.sh --check
   clean-lm4flash:
       bash tools/scripts/setup_lm4flash.sh --clean
   clean-lm4flash-cache:
       bash tools/scripts/setup_lm4flash.sh --clean-cache

Declare these targets phony, use recipe tabs in the real implementation,
and keep managed-tool lifecycle checks separate from validation of
explicit external build overrides. Keep bootstrap targets callable
independently of nanopb and the ARM compiler. Root Makefile remains the public interface; internal .mk
files for configuration, firmware, verification, documentation and
environment can be introduced later if maintainability justifies them.

Requirements: ENV-GEN-001 through ENV-GEN-012, ENV-TIVA-001 through
ENV-TIVA-017, ENV-ARM-001 through ENV-ARM-020,
ENV-LM4-001 through ENV-LM4-024, BUILD-OP-001/002/006/007/008/009/010/011.

Arm toolchain integration
-------------------------

The implemented ``make/toolchain.mk`` defines the managed cross-compiler
prefix. The native compiler (``HOST_CC``) remains independent. Both Linux
host distributions produce the same bare-metal firmware target.

Existing configuration (abridged)::

   TOOLS_DIR ?= .tools
   TOOLCHAIN_DIR ?= $(TOOLS_DIR)/toolchains/arm-none-eabi
   TOOLCHAIN_BIN_DIR := $(TOOLCHAIN_DIR)/bin
   CROSS_COMPILE ?= $(TOOLCHAIN_BIN_DIR)/arm-none-eabi-

   CC      := $(CROSS_COMPILE)gcc
   CXX     := $(CROSS_COMPILE)g++
   AS      := $(CROSS_COMPILE)as
   AR      := $(CROSS_COMPILE)ar
   OBJCOPY := $(CROSS_COMPILE)objcopy
   SIZE    := $(CROSS_COMPILE)size

The fragment additionally defines OBJDUMP, NM, READELF and GDB.
The root Makefile defers ARM_SYSROOT through recursive expansion
and retains CC for firmware linking. The explicit CROSS_COMPILE or
TOOLCHAIN_DIR build override does not change managed lifecycle paths.
No global PATH adjustment is made.

The unconditional nanopb include remains a fresh-checkout bootstrap
risk. Gate firmware-only includes and compiler-dependent evaluation
by workflow, including mixed-goal handling; do not conceal errors in
actual firmware builds.

Requirements: ENV-ARM-009 through ENV-ARM-020, BUILD-FW-008/009/010/012,
BUILD-OP-006/007/009/010.

Hardware programming tools (proposed)
-------------------------------------

lm4flash integration
~~~~~~~~~~~~~~~~~~~~

The managed flasher is a native host application, independent of the
Arm toolchain. It communicates with the supported LaunchPad ICDI
programmer using libusb. See the upstream project:
https://github.com/utzig/lm4tools.

Declare the lifecycle targets in ``make/dependencies.mk`` and delegate
to ``tools/scripts/setup_lm4flash.sh``. These targets must work without
TivaWare, the ARM compiler, initialized submodules or a connected board.
Pass the explicitly selected native compiler to the installer, for
example through HOST_CC, never the firmware CC/CROSS_COMPILE prefix.

The explicit ``flash`` target belongs with firmware operational targets
(or a dedicated hardware fragment). It uses the existing BIN_IMAGE
derived from BUILD_TYPE and TARGET, normally
``build/release/image.bin`` or ``build/debug/image.bin``.
It builds the selected artifact if necessary, verifies that it is a
valid, nonempty firmware BIN for the configured target, validates the
managed flasher and invokes it only when requested by the developer.

Proposed command interface (not implementation)::

   LM4FLASH ?= $(TOOLS_DIR)/bin/lm4flash

   # Conceptual command after dependency and tool validation:
   "$(LM4FLASH)" -v "$(BIN_IMAGE)"

The upstream interface supports -v for post-write verification and
-s for explicit serial selection; confirm these options at the approved
source revision. Provide a separate serial-selection variable when
multiple programmers may be attached. If the selected device cannot
be identified unambiguously, fail rather than silently program another
device. Do not change the image address or erase policy implicitly;
use the approved linker/image configuration and reviewed programmer
defaults. A failure in compilation, validation, device access,
programming or read-back verification fails the target.

An external LM4FLASH override may be supported with separate executable
and runtime compatibility validation. The managed check target always
checks .tools/bin/lm4flash; it must not claim an external executable
is a managed installation. Tool setup, normal compilation, tests, docs
and tool checks do not access USB, and the flash target never installs
dependencies implicitly. No script changes USB permissions or invokes
sudo. Device-access configuration belongs to developer setup guidance
under getting_started/.

Requirements: ENV-LM4-001 through ENV-LM4-024, ENV-TOOL-010,
BUILD-OP-007/008/011, BUILD-HW-001/002/004.

Future OpenOCD integration
~~~~~~~~~~~~~~~~~~~~~~~~~~

A future ``debug-server`` starts OpenOCD using the approved adapter and
board configuration. Existing ``debug`` continues to mean a debug build.
Hardware access remains explicit. OpenOCD version, configuration and
command lines are still pending.

Requirements: ENV-TOOL-011, BUILD-HW-001/003/004.

Cleanup policy
--------------

.. list-table::
   :header-rows: 1
   :widths: 39 61

   * - Target
     - Scope
   * - ``clean_obj``, ``clean_intermediate``
     - Selected firmware objects; intermediate target also removes ELF/MAP.
   * - ``clean``
     - Selected build/<configuration>/ tree.
   * - ``distclean``
     - All build outputs, generated protobuf sources/headers and compilation database.
   * - ``test-clean``, coverage and docs cleanup
     - Independent generated output trees.
   * - ``clean-tivaware`` (existing)
     - Managed SDK tree and its marker, not original installer or external SDK.
   * - ``clean-toolchain`` (existing)
     - Managed compiler tree and its marker; retain the archive cache.
   * - ``clean-toolchain-cache`` (existing)
     - Dedicated Arm archive cache; retain the compiler installation and all unrelated tools.
   * - ``clean-lm4flash`` (proposed)
     - Only managed .tools/bin/lm4flash and its installation metadata; retain the cached source.
   * - ``clean-lm4flash-cache`` (proposed)
     - Only dedicated lm4flash source cache; retain executable, metadata and other tool caches.

No compilation cleanup removes installed tools. Requirements:
BUILD-OP-003/004/005/009/010/011, ENV-GEN-010, ENV-TIVA-015,
ENV-ARM-019/020, ENV-LM4-019/020/021.

Baseline review and pending adjustments
---------------------------------------

* The unconditional nanopb makefile include can still interfere with
  bootstrap targets before dependencies exist. ARM_SYSROOT is now deferred.
  Gate firmware-specific initialization and keep build errors visible.
* The current PROTOC path is ./nanopb/generator/protoc, whereas the
  pinned submodule is third_party/nanopb. Resolve the generator from the
  configured dependency and validate its executable arrangement.
* Managed TivaWare and Arm compiler defaults are implemented. Preserve
  TIVAWARE_DIR, TOOLCHAIN_DIR and CROSS_COMPILE overrides and validate the
  selected tools rather than silently using an unrelated system compiler.
  Update help text which still names the obsolete TOOLCHAIN prefix variable.
* Prevent stale objects when strictness, compiler, sanitizer or other
  compilation settings change without a clean build (configuration
  fingerprints, separate directories or explicit invalidation).
* The current .gitignore excludes .tools/ and the installer staging directory
  has its own ignore file. Preserve these rules for the toolchain and cache.
* The help text describes format as affecting project and test sources;
  FORMAT_FILES currently derives from project source/header discovery.
  Reconcile the help and intended formatting scope.
* The Arm release, host-specific archives and checksums are pinned.
  Complete outstanding runtime/ABI and lifecycle verification separately.
* Pin the lm4tools source commit; implement and verify the native build,
  cache, hardware-independent checks and explicit flash target.
* Define supported OpenOCD version and hardware configuration separately.

No Makefile implementation has been changed by this document.
