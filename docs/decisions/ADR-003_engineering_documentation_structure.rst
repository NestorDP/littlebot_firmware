.. _adr_engineering_documentation_structure:

ADR-003: Engineering Documentation Structure and Traceability
=============================================================

:Status: Proposed
:Project: Littlebot
:Scope: Project-wide engineering documentation

Context
-------

The littlebot firmware project uses Sphinx for engineering documentation and Doxygen with
Breathe for source-derived API documentation. A consistent organization is
required to define where each type of information belongs and how documents
relate to one another.

Decision Drivers
----------------

* Clear separation of engineering concerns.
* A single authoritative source for each engineering statement.
* Traceability between requirements, design, implementation and verification.
* Cohesion between component design and interface contracts.
* Maintainability and scalability across the firmware subsystems.
* Preservation of existing requirement identifiers and decision history.
* Automatic generation of API documentation from source code.
* Compatibility with the existing Sphinx, Doxygen, Breathe and Read the Docs
  infrastructure.

Considered Alternatives
-----------------------

* Monolithic contracts: simple to locate, but mix requirements, design,
  verification and API declarations.
* Separate architecture and design directories: clear separation at large
  scale, but creates unnecessary navigation and duplication for Littlebot.
* Unified design dimension with separate requirements, ADRs, verification
  and API integration: retains distinct engineering purposes while
  keeping technical explanations together.

Decision
--------

Adopt the third alternative. Architecture is part of the design dimension,
not an independent top-level directory. System-wide design pages describe
system organization and shared constraints; subsystem and component
design pages describe technical solutions in their architectural context.

.. code-block:: text

   docs/
   |-- index.rst
   |-- getting_started/
   |-- requirements/
   |-- decisions/
   |-- design/
   |   |-- index.rst
   |   |-- firmware_architecture.rst
   |   |-- component01/
   |   |-- component02/
   |   `-- component03/
   |-- verification/
   |-- api/
   `-- engineering/

Sphinx configuration, Doxygen configuration, static assets and templates
remain documentation infrastructure and may be retained in their existing
locations.


.. list-table:: Firmware engineering documentation responsibilities
   :header-rows: 1
   :widths: 23 42 35

   * - Location
     - Authoritative information
     - Main question
   * - ``requirements/``
     - Firmware, subsystem and component requirements,
       functional and non-functional constraints, and
       requirement identification conventions.
     - What must the firmware satisfy?
   * - ``decisions/``
     - Architectural decisions, considered alternatives,
       decision rationale, and architectural consequences.
     - Why was the solution selected?
   * - ``design/``
     - General firmware architecture, architectural layers,
       component relationships, resource ownership, hardware
       allocation, microcontroller peripheral configuration,
       interface contracts, mathematical and numerical models,
       internal design, and behavioral specifications.
     - How is the firmware organized, and how do its
       components work?
   * - ``verification/``
     - Verification strategy, verification plans, test
       specifications, acceptance criteria, requirement-to-test
       traceability, and verification evidence.
     - How is firmware conformity demonstrated?
   * - ``api/``
     - Sphinx navigation and integration of API references
       automatically generated from source code using
       Doxygen and Breathe.
     - How is the implemented API used?
   * - ``engineering/``
     - Firmware development processes, coding standards,
       documentation conventions, engineering practices,
       and contribution guidelines.
     - How is firmware engineering conducted?
   * - ``getting_started/``
     - Development environment setup, dependency installation,
       build instructions, and introductory usage guidance.
     - How does a contributor begin?


The ``doxygen/`` directory, when used, contains generation configuration,
not manually replicated API documentation. Static assets and Sphinx
templates are infrastructure supporting the engineering documents.

Firmware Design Documentation
-----------------------------

The firmware design documentation shall contain both
the general firmware architecture and the detailed
design of firmware subsystems and components.

The general firmware architecture shall establish the
architectural layers, component responsibilities,
dependency rules, integration mechanisms and resource
ownership.

Detailed component design documentation shall be
organized by firmware subsystem, including communication,
motor and control subsystems.

Each component design may include:

* Architectural context.
* Hardware resource allocation.
* Microcontroller peripheral configuration.
* Interface contracts.
* Mathematical and numerical models.
* Internal and behavioral design.
* Timing and concurrency constraints.
* Error handling.

Hardware information shall be included when necessary
to explain firmware behavior and implementation.

System-level architecture, electrical and mechanical
hardware design, ROS 2 software architecture and
simulation architecture shall be maintained in their
respective repositories.

The firmware repository shall reference external
documentation when necessary rather than duplicate
information maintained by other repositories.

API Documentation
-----------------

The C source and header files are the authoritative source for implemented
declarations, data types, parameters and source-level API descriptions.

Doxygen shall extract the API information and generate documentation data.
Breathe shall integrate the resulting Doxygen XML into the Sphinx
documentation. The ``api/`` directory shall contain lightweight integration
and navigation pages rather than manually reproduced declarations.

API pages may use Doxygen groups or file directives according to the
existing build configuration. Group-based organization is preferred when
several source files belong to a single component.

The component interface contract remains a manually maintained engineering
specification of observable behavior, preconditions, postconditions,
invariants, error semantics and concurrency obligations. It is distinct
from the generated reference for the implemented API. Any inconsistency
between the contract and implementation shall be reviewed, not resolved
by silently changing the contract to match the code.

Traceability and Information Ownership
--------------------------------------

* Normative requirements shall be defined once in the requirements
  dimension and retain stable identifiers.
* Architecture views shall describe system organization and reference
  applicable requirements and decisions.
* ADRs shall record the rationale for significant decisions rather than
  duplicate detailed design specifications.
* Design documents shall reference applicable requirements and ADRs and
  define the interface and design solution.
* Verification plans shall map verification objectives to requirements,
  interface guarantees and acceptance criteria.
* Verification status shall be distinguished from planned coverage;
  a mapped test is not evidence of a successful test.
* Generated API references shall reflect the source revision being
  documented.
* Stable Sphinx labels and cross-references shall connect related documents.
  Existing identifiers shall be preserved during migration or explicitly
  mapped when a change is unavoidable.

For example, the PWM requirement ``PWM-CFG-001`` establishes that both
channels share the configured period. The design and verification documents
reference the requirement rather than independently restating it as a new
normative requirement.

A typical Sphinx reference is:

.. code-block:: rst

   :ref:`PWM-CFG-001 <pwm-cfg-001>`

Documentation may include contextual summaries of authoritative information
when necessary for comprehension, provided that the authoritative source
is identified and the summary does not introduce competing requirements.


Consequences
------------

Positive Consequences
~~~~~~~~~~~~~~~~~~~~~

* Clear ownership and purpose for each engineering documentation section.

* Reduced documentation fragmentation by integrating firmware architecture and detailed component
  design into a single documentation dimension.

* Improved readability and navigation through subsystem-oriented design documentation.

* Improved cohesion between architectural context, hardware configuration, mathematical models,
  interface contracts, and internal design.

* Reduced duplication of requirements, technical specifications, and API declarations.

* Improved traceability between requirements, architectural decisions, design specifications,
  and verification activities.

* Clear separation of documentation responsibilities between firmware and other Littlebot
  repositories.

* Simplified documentation maintenance and incremental extension as firmware components evolve.

* Source-derived API documentation remains aligned with the documented implementation revision when
  generation succeeds.

Negative Consequences
~~~~~~~~~~~~~~~~~~~~~

* Additional effort is required to migrate existing documents and consolidate architecture and
  design information.

* Component design documents may become extensive, requiring careful internal organization or
  further subdivision as component complexity increases.

* Cross-references, navigation indexes, and stable requirement identifiers require continuous
  maintenance.

* Shared architectural information requires explicit ownership to avoid duplication between general
  firmware architecture and component design documents.

* Cross-repository references require coordination when hardware specifications, system
  architecture, or external interfaces change.

* Readers may still need to consult requirements, architectural decisions, and verification
  documents to obtain complete engineering traceability.

* Doxygen and Breathe remain dependencies of the integrated API documentation build.

* Documentation and source code changes require coordinated review when they affect requirements,
  interface behavior, design specifications, or architectural decisions.


Related Decisions
-----------------

* Firmware Layered Architecture (foundational firmware ADR).
* Object-Oriented Design Emulation in C (where applicable).
* Hardware Abstraction and Driver Interfaces (where applicable).
* PWM Driver Architecture and Resource Ownership (component-level ADR).

The exact ADR identifiers and links shall be reconciled with the project catalogue before adoption.
