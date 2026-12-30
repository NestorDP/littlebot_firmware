.. _adr_016:

ADR-016: Repository Structure and Tool Management
=================================================

:Status: Proposed
:Priority: High
:Scope: Littlebot firmware repository

Context
-------

The Littlebot firmware repository contains embedded C source code,
public headers, hardware drivers and interfaces, FreeRTOS integration,
communication message definitions, host-side tests, engineering
documentation, external dependencies and development tooling.

The repository must support both firmware development for the
TM4C123 microcontroller and independent host-side verification.
Development tools and the TivaWare SDK introduce additional
dependencies that are not part of the Littlebot source code.

Without explicit directory responsibilities, project-owned code,
third-party sources, tool installers, locally installed tools and
generated artifacts can become mixed. This makes dependency ownership,
version control, environment setup and reproducible builds more
difficult.

The repository structure must remain consistent with the layered
firmware architecture defined in ADR-001 and the documentation
organization defined in ADR-003, while allowing the source tree to
evolve incrementally during refactoring.

Decision Drivers
----------------

* Clear ownership and separation of repository contents.
* Visibility of hardware abstraction and firmware implementation boundaries.
* Support for embedded builds, host-side tests and documentation generation.
* Reproducible development environments through explicit tool and
  dependency versions.
* Separation of maintained build logic from locally installed software.
* Prevention of accidental commits of generated artifacts, installers
  and local environment state.
* Respect for third-party licensing and redistribution constraints.
* Incremental migration without unnecessary disruption of existing builds.

Considered Alternatives
-----------------------

Flat repository organization
~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Keep firmware source, dependencies, build scripts and tools together
in a minimal directory structure. This is convenient for a small
prototype but obscures ownership and becomes harder to maintain as
hardware drivers, tests and tooling grow.

System-wide development environment
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Install all required tools and SDKs globally and rely on the host
operating system to provide them. This reduces the repository's
local installation footprint but creates implicit dependencies on
the host configuration and may introduce version conflicts between
projects.

Vendor all development tools and SDKs
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Store the complete dependencies, tool executables and SDK contents
directly in the repository. This can make some resources immediately
available after checkout, but increases repository size, introduces
platform-specific binaries and may conflict with redistribution terms.

Structured repository with local tool provisioning
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Separate project source, public headers, tests, documentation,
third-party dependencies, build logic and provisioning scripts.
Install locally managed tools and SDKs into an ignored repository-local
directory using version-controlled configuration and setup scripts.

Decision
--------

Adopt a responsibility-oriented repository structure and a
project-local provisioning model for managed development tools.

The repository shall distinguish between:

* Project-owned source code and public declarations.
* Firmware build definitions and dependency configuration.
* Third-party source dependencies and external SDK acquisition inputs.
* Unit and integration verification resources.
* Engineering documentation.
* Version-controlled tool provisioning configuration and scripts.
* Locally provisioned tools and SDK installations.
* Generated build and analysis artifacts.

The directory structure shall support the architectural boundaries
defined by the firmware design. Directory placement does not by itself
enforce dependency direction; build definitions, include dependencies
and code review shall maintain those boundaries.

Repository Structure
--------------------

The following tree represents the current repository organization
with the proposed local tool directory made explicit. It is an
orientation view rather than an exhaustive inventory.

.. code-block:: text

   littlebot_firmware/
   |-- .tools/                    # Local installations (ignored)
   |   `-- sdk/
   |       `-- tivaware/          # Extracted complete TivaWare SDK
   |-- build/                     # Generated build outputs (ignored)
   |-- docs/
   |-- include/
   |   |-- littlebot_firmware/
   |   `-- littlebot_hal/
   |-- make/
   |-- src/
   |   |-- littlebot_hal/
   |   |   |-- hardware_driver/
   |   |   `-- interface/
   |   |-- FreeRTOSConfig.h
   |   |-- littlebot_msg.options
   |   |-- littlebot_msg.proto
   |   |-- littlebot_msg.pb.c
   |   |-- littlebot_msg.pb.h
   |   |-- main.c
   |   |-- pid_controller.c
   |   |-- startup.c
   |   |-- syscalls.c
   |   |-- task_communication.c
   |   `-- task_motor_controller.c
   |-- tests/
   |   |-- integration/
   |   |-- third_party/
   |   `-- unit/
   |-- third_party/
   |   |-- FreeRTOS/
   |   |-- nanopb/
   |   `-- tivaware/              # Local SDK installer staging
   |-- tools/
   |   |-- config/
   |   `-- scripts/
   |-- .clang-format
   |-- .clang-tidy
   |-- .gitignore
   |-- .gitmodules
   |-- compile_commands.json       # Generated analysis database
   |-- LICENSE
   `-- Makefile

The source tree currently contains functionality and task files
directly under ``src/``. A future physical separation into additional
layer-specific subdirectories may be introduced during refactoring,
provided the architecture and build definitions remain consistent.
This ADR does not require an immediate relocation of existing files.

Directory Responsibilities
--------------------------

.. list-table:: Repository directory responsibilities
   :header-rows: 1
   :widths: 24 51 25

   * - Location
     - Responsibility
     - Version-control policy
   * - ``include/``
     - Project-owned public headers and component declarations.
     - Tracked.
   * - ``src/``
     - Firmware implementation, platform integration and message schema
       resources.
     - Tracked; generated message sources follow the explicit code
       generation policy.
   * - ``make/``
     - Makefile fragments and reusable build definitions.
     - Tracked.
   * - ``tests/``
     - Host-side and target verification source, test resources and
       test-only dependencies.
     - Tracked source and pinned dependencies; generated output ignored.
   * - ``third_party/``
     - External firmware dependencies and designated acquisition
       locations for externally supplied SDK installers.
     - Pinned dependency references; local installers ignored.
   * - ``tools/``
     - Maintained configuration and scripts for installing and managing
       the development environment.
     - Tracked.
   * - ``.tools/``
     - Locally provisioned tool and SDK installations and installation
       metadata.
     - Ignored.
   * - ``build/``
     - Generated firmware images, objects, dependency files, test
       executables, coverage and other build outputs.
     - Ignored.
   * - ``docs/``
     - Maintained engineering documentation and documentation build
       configuration.
     - Tracked sources; generated documentation ignored.

Source and Header Organization
------------------------------

The ``include/`` directory contains the project-owned declarations
that other firmware components may consume. Namespaces in the
directory structure identify the component or architectural boundary.

* ``include/littlebot_hal/`` contains HAL public declarations.
* ``include/littlebot_firmware/`` contains public declarations for
  firmware functionality and integration components.

Private implementation declarations should remain local to the
corresponding implementation where practical. Public interfaces
shall not expose private state or platform dependencies
unnecessarily.

The ``src/`` directory contains the corresponding implementations.

* ``src/littlebot_hal/interface/`` contains the implementations of
  hardware-independent interface operations.
* ``src/littlebot_hal/hardware_driver/`` contains concrete
  platform-specific drivers and backend implementations.
* Functional logic and RTOS tasks remain identifiable by their
  responsibilities even while their files reside directly in
  ``src/``.
* Entry-point, startup, system-call adaptation and FreeRTOS
  configuration belong to the firmware or platform integration
  boundary.

Communication schemas and nanopb options are source inputs. The
generated message declarations and implementation shall follow an
explicit policy defining whether generated files are committed or
regenerated during the build. If committed, regeneration shall be
reproducible using the selected generator version.

These rules complement :ref:`adr_002` and :ref:`adr_004`; they do
not redefine their abstraction or dependency standards.

Build System Organization
-------------------------

The root ``Makefile`` is the principal entry point for firmware build
and verification workflows. The ``make/`` directory contains
maintained fragments used to organize build definitions.

Detailed compiler and linker settings, dependency paths, target
definitions, host-test configuration and build commands shall be
described in the build-system design documentation, rather than
duplicated in this ADR.

Build outputs shall be directed to ``build/`` or an explicitly
configured generated-output directory. Host-side test outputs shall
be isolated from target firmware objects to avoid mixing incompatible
toolchains and compilation options.

The compilation database ``compile_commands.json`` is a generated
analysis artifact and should not be treated as an authoritative
maintained build definition. Its generation and location shall be
documented.

Development Tools and Local Environment
---------------------------------------

The distinction between ``tools/`` and ``.tools/`` is intentional.

Version-controlled tools directory
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The ``tools/`` directory contains the project-owned definitions of
the development environment, not the resulting installations.

* ``tools/config/`` contains version declarations, expected
  checksums and other provisioning configuration when applicable.
  A version manifest such as ``versions.env`` shall identify
  required versions of managed dependencies and tools.
* ``tools/scripts/`` contains installation, validation,
  environment-setup and other supported tooling scripts.
* Scripts and their configuration shall be reviewed and maintained
  in version control.
* Supported host prerequisites and any externally acquired
  resources shall be documented.

Locally provisioned .tools directory
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The ``.tools/`` directory is the repository-local installation
prefix for development resources managed by the project. It is
generated or populated during environment setup and shall not be
committed to Git.

The minimum planned layout is:

.. code-block:: text

   .tools/
   `-- sdk/
       `-- tivaware/

Additional subdirectories may be introduced as provisioning is
implemented, for example ``bin/`` for locally installed executables,
``toolchains/`` for managed compiler distributions and
``metadata/`` for installation records. These examples do not
assert that such tools are currently installed or require all host
tools to be installed locally.

The directory shall:

* Contain only locally managed development resources and associated
  installation metadata.
* Permit different repositories or checkouts to use different
  supported tool versions without requiring conflicting system-wide
  installations.
* Be reconstructible using the documented prerequisites, pinned
  configuration, acquisition inputs and provisioning scripts.
* Avoid storing unique project source code, user credentials or
  irreplaceable engineering data.
* Remain independent of firmware clean operations that only remove
  generated build artifacts.

The Makefile and development scripts shall resolve managed tool
and SDK paths consistently from the repository root or an explicit
documented override, rather than relying on developer-specific
absolute paths. System-provided tools remain permitted when their
requirements and version policy are documented.

TivaWare SDK Provisioning
~~~~~~~~~~~~~~~~~~~~~~~~~

The project adopts the complete SDK installation approach.

The ``third_party/tivaware/`` directory is a designated staging
location for the externally obtained TivaWare installer. The complete
SDK shall be extracted into ``.tools/sdk/tivaware/``.

.. code-block:: text

   tools/config/          Required version and expected checksum
           |
           v
   tools/scripts/         Provisioning and validation
           |
           | reads installer from third_party/tivaware/
           v
   .tools/sdk/tivaware/   Complete local SDK installation
           |
           v
   Makefile + make/       Resolve SDK headers and libraries

The installer and extracted SDK shall not be committed as ordinary
project source. The acquisition procedure shall respect the applicable
TivaWare license and manifest. A tracked README or another
project-owned placeholder may retain the installer staging directory
in a fresh checkout without redistributing the installer.

Provisioning shall verify the expected SDK version, installer
availability and checksum, extraction prerequisites and the extracted
directory structure. It shall record the installed version and
installer checksum and support idempotent execution when the
installation is already valid. Invalid or incomplete installations
shall be reported without silently claiming success.

This ADR establishes provisioning boundaries. Exact paths within the
SDK, installer names, checksum values, extraction commands and
installation-script requirements belong in the build-tool design
documentation and maintained configuration.

Third-Party Dependency Management
---------------------------------

The ``third_party/`` directory contains external dependencies used
by the firmware, including FreeRTOS and nanopb. Dependencies
managed as Git submodules shall be represented by their pinned
repository revisions and the relevant ``.gitmodules`` configuration.
The project shall document the acquisition and update procedure for
dependencies using other mechanisms.

Test-only external dependencies belong under
``tests/third_party/``. They shall not enter the target firmware
build unless explicitly justified.

Third-party source or binary redistribution shall be evaluated
against the applicable license. Project-owned adaptations should
remain distinguishable from vendor code. Local provisioning does
not remove the obligation to follow acquisition, use and
redistribution terms.

Verification and Documentation
------------------------------

The ``tests/unit/`` directory contains component-level tests and
their supporting test doubles, as appropriate. The
``tests/integration/`` directory contains tests exercising
interactions between components or target integration. Test
dependencies used only for verification belong in
``tests/third_party/``.

The ``docs/`` directory follows the organization defined in
:ref:`adr_003`:

.. code-block:: text

   docs/
   |-- decisions/
   |-- design/
   |-- getting_started/
   `-- api/

Build-system and development-tool documentation should be grouped
within a dedicated subject directory under ``docs/design/``.
The recommended organization is:

.. code-block:: text

   docs/design/build_system/
   |-- index.rst
   |-- requirements.rst
   |-- makefile.rst
   `-- tools.rst

The directory name is a proposed documentation convention.

* The requirements document defines the expected development
  environment, tool provisioning and build capabilities.
* The Makefile document explains the build-system organization
  and implementation.
* The tools document explains the maintained configuration and
  provisioning scripts.

Getting-started instructions shall explain how to obtain required
external inputs and prepare a fresh development environment.
Detailed implementation requirements and verification procedures
remain in the corresponding design files.

Version-Control Policy
----------------------

The repository shall track project-owned sources, maintained
documentation, configuration, build definitions, test sources,
installation scripts and dependency references.

The repository shall exclude locally generated installation and
build artifacts. A representative root .gitignore policy is:

.. code-block:: gitignore

   /.tools/
   /build/
   /compile_commands.json
   /third_party/tivaware/*
   !/third_party/tivaware/README.rst
   !/third_party/tivaware/.gitkeep

This is an illustrative subset to integrate with the existing
ignore rules, not a replacement for them. The negated patterns
permit optional tracked placeholders; use only the names actually
adopted by the repository. The staging-directory rule assumes
TivaWare is externally acquired rather than managed as a tracked
source dependency.

Generated message artifacts require their own explicit policy;
a general ignore rule shall not remove source inputs or intentionally
committed generated files. Git ignore rules do not untrack files
that have already been committed. Existing tracked artifacts shall
be reviewed before changing their tracking state.

Acceptance and Migration
------------------------

The repository structure can be considered adopted when:

* Each maintained directory has an identified responsibility.
* A fresh checkout provides the tracked build and provisioning
  definitions and dependency references.
* Documented setup can provision the selected SDK from an authorized
  installer and validate its version and integrity.
* Embedded firmware builds, host-side tests and documentation
  workflows resolve their dependencies using documented paths.
* Generated output and local installations remain untracked.
* A firmware clean operation does not unexpectedly remove the SDK
  or other provisioned tools.
* Repeated setup validates or reuses the correct installation and
  reports failures clearly.
* Architectural dependencies remain consistent with the related
  firmware ADRs.

These are acceptance objectives, not a claim that the current
repository has already satisfied them. Existing content may be
migrated progressively, updating build paths, include paths and
documentation together.

Consequences
------------

Positive Consequences
~~~~~~~~~~~~~~~~~~~~~

* Clear separation between Littlebot source code, third-party
  dependencies, tools and generated outputs.
* Explicit ownership and maintainability of provisioning scripts.
* More reproducible development environments through version
  selection and integrity checks.
* Reduced dependence on developer-specific paths and conflicting
  system-wide installations.
* Smaller repository history without locally installed SDKs and
  generated build artifacts.
* Better consistency between firmware architecture, verification
  and documentation.
* Easier diagnosis of missing or incompatible dependencies.

Negative Consequences
~~~~~~~~~~~~~~~~~~~~~

* Initial setup requires provisioning and validation steps.
* Complete local SDK installations consume disk space and may be
  duplicated across separate checkouts.
* Version manifests and setup scripts require maintenance.
* Developers must obtain external installers through an authorized
  acquisition procedure.
* Build definitions must correctly resolve local tool and
  dependency paths.
* Directory migrations can temporarily require coordinated changes
  to source includes, test targets and documentation.
* Reproducibility still depends on supported host prerequisites,
  availability of external inputs and verified configuration.

Related Decisions
-----------------

* ADR-001: Firmware Layered Architecture.
* :ref:`adr_002`.
* :ref:`adr_003`.
* :ref:`adr_004`.

This ADR defines repository organization, dependency placement and
local development-environment provisioning policy. Component-level
behavior, tool-specific requirements, commands and detailed Makefile
or script implementation remain in the corresponding design
documentation.
