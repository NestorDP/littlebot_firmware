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
``b8ae7b572e8be537347e5fb42243cd3ee52ff633``.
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
         +-- Environment ------- tools/scripts/ (TivaWare existing; ARM proposed)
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
   * - ``TOOLCHAIN``
     - ``arm-none-eabi-``
     - Existing PATH-based cross-toolchain prefix; proposed managed prefix ``.tools/toolchains/arm-none-eabi/bin/arm-none-eabi-``. Explicit overrides remain supported.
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
   * - ``ARM_TOOLCHAIN_DIR`` (proposed)
     - .tools/toolchains/arm-none-eabi
     - Fixed repository-managed toolchain root for default executable resolution.
   * - ``ARM_TOOLCHAIN_CACHE_DIR`` (proposed)
     - .tools/cache/arm-none-eabi
     - Dedicated downloaded archive cache; lifecycle targets use the fixed project-owned path.
   * - ``ENV_PROFILE`` (proposed)
     - all
     - Selected development environment scope.
   * - ``LM4FLASH``, ``OPENOCD`` (proposed)
     - Validated executable
     - Hardware tool selection.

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
dependencies implicitly. The TivaWare targets already reside in ``make/dependencies.mk``. Add the Arm toolchain targets to the same
fragment; aggregate environment management remains proposed.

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
     - Proposed
   * - ``make check-toolchain``
     - Verify the installed managed toolchain without network or cache.
     - Proposed
   * - ``make clean-toolchain``
     - Remove the extracted managed toolchain and metadata only; preserve cached archives.
     - Proposed
   * - ``make clean-toolchain-cache``
     - Remove the toolchain download cache only; preserve the installed compiler.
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

Illustrative delegation (TivaWare commands reflect the existing script;
ARM and aggregate environment entries are proposed, not a patch)::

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

Declare these targets phony, use recipe tabs in the real implementation,
and keep managed-tool lifecycle checks separate from validation of
explicit external build overrides. Keep bootstrap targets callable
independently of nanopb and the ARM compiler. Root Makefile remains the public interface; internal .mk
files for configuration, firmware, verification, documentation and
environment can be introduced later if maintainability justifies them.

Requirements: ENV-GEN-001 through ENV-GEN-012, ENV-TIVA-001 through
ENV-TIVA-017, ENV-ARM-001 through ENV-ARM-020,
BUILD-OP-001/002/006/007/008/009/010.

Arm toolchain integration (proposed)
------------------------------------

The managed toolchain uses the same project-local provisioning model as
TivaWare, following ADR-016. The native compiler (``HOST_CC``) remains
independent. Both Linux host distributions produce the same bare-metal
firmware target; host selection happens in the installation script, not
through duplicated compiler recipes.

The following configuration illustrates the target design; it is not yet
implemented::

   TOOLS_DIR         := .tools
   ARM_TOOLCHAIN_DIR := $(TOOLS_DIR)/toolchains/arm-none-eabi
   TOOLCHAIN         ?= $(abspath $(ARM_TOOLCHAIN_DIR))/bin/arm-none-eabi-

   CC      := $(TOOLCHAIN)gcc
   CXX     := $(TOOLCHAIN)g++
   AS      := $(TOOLCHAIN)as
   LD      := $(TOOLCHAIN)ld
   AR      := $(TOOLCHAIN)ar
   OBJCOPY := $(TOOLCHAIN)objcopy
   SIZE    := $(TOOLCHAIN)size

Use the same selected prefix consistently for compilation, linking,
conversion, size reporting and sysroot discovery. The existing
``TOOLCHAIN`` override permits a separately managed compiler; its prefix
includes the trailing hyphen. Actual firmware operations must validate
the selected tools and applicable version/ABI policy. No implicit PATH
fallback is used for the managed default, and no global PATH update is
performed.

Lifecycle targets always operate on the fixed repository-managed paths,
regardless of an external TOOLCHAIN override. Aggregate
``setup ENV_PROFILE=firmware`` provisions the managed compiler by explicit
request, while ordinary firmware builds only validate prerequisites.
Managed checks validate provenance and compatibility; an external compiler
has separate compatibility checks and is never deleted by these targets.

The current Makefile unconditionally includes nanopb rules and evaluates
ARM_SYSROOT at parse time. The new bootstrap targets (and existing SDK
targets) need to run in a fresh checkout without invoking the cross
compiler. Gate compiler/submodule-dependent initialization by workflow,
including mixed-goal handling, or separate the bootstrap entry path.
Do not mask missing prerequisites for actual firmware operations.

Requirements: ENV-ARM-009 through ENV-ARM-020, BUILD-FW-008/009/010/012,
BUILD-OP-006/007/009/010.

Hardware programming tools (proposed)
-------------------------------------

A future ``flash`` target explicitly invokes lm4flash with the selected
firmware BIN. A future ``debug-server`` starts OpenOCD using the approved
adapter/board configuration. The existing ``debug`` target continues to
mean a debug build, not a debugger. Hardware tool installation and
hardware access remain separate. The versions, configuration and exact
command lines are pending selection.

Requirements: ENV-TOOL-010/011, BUILD-HW-001 through BUILD-HW-004.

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
   * - ``clean-toolchain`` (proposed)
     - Managed compiler tree and its marker; retain the archive cache.
   * - ``clean-toolchain-cache`` (proposed)
     - Dedicated Arm archive cache; retain the compiler installation and all unrelated tools.

No compilation cleanup removes installed tools. Requirements:
BUILD-OP-003/004/005/009/010, ENV-GEN-010, ENV-TIVA-015, ENV-ARM-019/020.

Baseline review and pending adjustments
---------------------------------------

* The unconditional nanopb makefile include and eager ARM sysroot query
  can interfere with bootstrap targets before dependencies exist. Gate
  firmware-specific initialization appropriately; keep errors visible
  in actual firmware builds.
* The current PROTOC path is ./nanopb/generator/protoc, whereas the
  pinned submodule is third_party/nanopb. Resolve the generator from the
  configured dependency and validate its executable arrangement.
* The managed SDK default has been introduced; preserve the explicit TIVAWARE_DIR
  override. Introduce the equivalent managed compiler prefix and validate the
  selected toolchain rather than silently using an unrelated system compiler.
* Prevent stale objects when strictness, compiler, sanitizer or other
  compilation settings change without a clean build (configuration
  fingerprints, separate directories or explicit invalidation).
* The current .gitignore excludes .tools/ and the installer staging directory
  has its own ignore file. Preserve these rules for the toolchain and cache.
* The help text describes format as affecting project and test sources;
  FORMAT_FILES currently derives from project source/header discovery.
  Reconcile the help and intended formatting scope.
* Pin the Arm release and both host-specific official archive URLs and checksums;
  verify the full compiler version and expected host/target distinction.
* Define supported tool versions and hardware configuration before
  enabling future hardware tooling.

No Makefile implementation has been changed by this document.
