.. _adr_engineering_documentation_structure:

ADR-003: Engineering Documentation Structure and Traceability
=============================================================

:Status: Proposed
:Project: Littlebot
:Scope: Project-wide documentation organization, with a concrete firmware structure

Context
-------

The Littlebot firmware project uses Sphinx for engineering documentation and
Doxygen with Breathe for source-derived API documentation. A consistent
organization is required to define where each type of information belongs
and how documents relate to one another.

The firmware follows a layered architecture with hardware abstraction,
functionalities and RTOS components. The hardware abstraction layer (HAL)
contains platform-independent interfaces and concrete hardware drivers.
Component requirements, contracts, hardware configuration and design are
closely related but serve different engineering purposes.

The documentation structure shall reflect these architectural boundaries
without duplicating requirements or mixing design specifications with
verification evidence and generated API references.

Decision Drivers
----------------

* Clear separation of engineering concerns and architectural layers.
* A single authoritative source for each engineering statement.
* Traceability between requirements, decisions, design, implementation and
  verification.
* Cohesion between component requirements, design and interface contracts.
* Explicit separation of hardware-independent interfaces and concrete drivers.
* Maintainability and scalability across firmware components.
* Preservation of existing requirement identifiers and decision history.
* Automatic generation of API documentation from source code.
* Compatibility with the existing Sphinx, Doxygen, Breathe and Read the Docs
  infrastructure.

Considered Alternatives
-----------------------

* Monolithic contracts: simple to locate, but mix requirements, design,
  configuration, verification and API declarations.
* Separate top-level requirements, architecture and design hierarchies:
  provides distinct documentation dimensions, but scatters closely related
  component information and duplicates navigation across firmware layers.
* Unified, layer-oriented design hierarchy with separate component documents
  for requirements, contracts, hardware configuration and design, and
  independent decisions, verification and API sections: preserves distinct
  information responsibilities while keeping component specifications together.

Decision
--------

Adopt the third alternative. Architecture is part of the design dimension,
not an independent top-level directory. Requirements are maintained within
the design hierarchy according to their scope, not in a separate top-level
requirements directory.

General firmware design pages describe architectural organization and shared
constraints. Component directories follow the firmware layers. Each
component has separate engineering documents with clearly defined information
ownership.

The following is the adopted documentation hierarchy. Collapsed directories
may contain additional pages. The files shown for Serial Port and UART
illustrate the convention, rather than assert that all proposed documents
are already implemented in the repository.

.. code-block:: text

   docs/
   |-- index.rst
   |-- api/
   |-- decisions/
   |-- design/
   |   |-- index.rst
   |   |-- functionalities/
   |   |-- hal/
   |   |   |-- driver/
   |   |   |   |-- encoder/
   |   |   |   |-- motor/
   |   |   |   |-- pwm/
   |   |   |   +-- uart/
   |   |   |       |-- uart_design.rst
   |   |   |       |-- uart_driver_contract.rst
   |   |   |       |-- uart_hardware_configuration.rst
   |   |   |       +-- uart_requirements.rst
   |   |   +-- interface/
   |   |       +-- serial/
   |   |           |-- serial_port_contract.rst
   |   |           |-- serial_port_design.rst
   |   |           +-- serial_port_requirements.rst
   |   +-- rtos/
   |-- getting_started/
   |-- images/
   |-- verification/
   |-- conf.py
   |-- Doxyfile
   +-- requirements.txt

There shall be no parallel top-level architecture, requirements or engineering
documentation hierarchy. The root requirements.txt specifies documentation
build dependencies; it is not a firmware requirements document.

Sphinx configuration, Doxygen configuration, static assets and templates are
documentation infrastructure. They may be retained in their existing
locations and do not constitute additional engineering information dimensions.

Documentation Responsibilities
------------------------------

.. list-table:: Engineering documentation information ownership
   :header-rows: 1
   :widths: 24 44 32

   * - Location
     - Authoritative information
     - Main question
   * - ``design/``
     - General firmware architecture, shared requirements, architectural
       layers and relationships, component requirements and contracts,
       hardware configuration, mathematical models and detailed design.
     - What must the firmware satisfy, and how is it designed?
   * - ``decisions/``
     - Architectural decisions, considered alternatives, rationale,
       consequences and adopted engineering conventions expressed as ADRs.
     - Why was the solution or convention selected?
   * - ``verification/``
     - Verification plans, test specifications, requirement-to-test
       mappings, test methods, acceptance criteria, reports and evidence.
     - How is conformity demonstrated?
   * - ``api/``
     - Navigation and integration of API references generated from source
       with Doxygen and Breathe.
     - What API is implemented, and how is it used?
   * - ``getting_started/``
     - Environment setup, dependencies, build, introductory usage and
       practical development/contribution workflows.
     - How does a contributor begin and perform common tasks?
   * - ``images/``
     - Diagrams, illustrations and visual assets referenced from
       the engineering documents.
     - Which visual assets support the documentation?

Engineering standards adopted as architectural decisions, including the C
abstraction and documentation conventions, shall be maintained in their
applicable ADRs. Repeatable setup, build and contribution procedures belong
in getting_started. Machine-readable implementation standards remain in
their authoritative repository configuration or source. Supporting pages
may reference these sources without maintaining a competing standard.

Firmware Design Documentation
-----------------------------

General firmware architecture
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

The general firmware architecture shall establish the architectural layers,
component responsibilities, dependency rules, integration mechanisms,
resource ownership and other shared constraints.

Firmware-wide requirements shall be maintained in a dedicated requirements
page at the appropriate common design scope when needed, for example
``design/firmware_requirements.rst``. Layer-wide requirements may be maintained
at the corresponding layer scope if justified. These optional pages are
introduced only when requirements actually apply to multiple components.

Component requirements shall be maintained in their owning component's
requirements file. A requirement derived from a shared requirement or
interface contract shall reference its parent requirement. A shared
requirement shall not be copied into each dependent component as an
independent normative statement.

Architectural layers
~~~~~~~~~~~~~~~~~~~~

.. list-table:: Firmware design organization
   :header-rows: 1
   :widths: 32 68

   * - Location
     - Responsibility
   * - ``design/hal/interface/``
     - Platform-independent abstractions, public contracts, observable
       behavior, lifecycle, status codes and substitution requirements.
   * - ``design/hal/driver/``
     - Concrete HAL drivers and hardware backends, including device-specific
       configuration, resource allocation, hardware operations and recovery.
   * - ``design/functionalities/``
     - Firmware functionality built on HAL abstractions, such as communication,
       estimation and control algorithms; behavioral and numerical models,
       data flow and dependencies where applicable.
   * - ``design/rtos/``
     - RTOS tasks, scheduling, task interactions, synchronization, timing,
       resource coordination and integration with firmware functionalities.

A component shall be documented under its owning architectural layer.
Subsystems spanning multiple layers shall be explained through architecture
views and cross-references rather than duplicating component documents.
For example, a communication functionality may depend on the Serial Port
interface, which a UART driver implements. These are distinct components
with distinct responsibilities and documentation.

Component documentation
~~~~~~~~~~~~~~~~~~~~~~~

The following component document roles shall be used. Document basenames
identify the component and document role, using lowercase,
underscore-separated names.

.. list-table:: Component document conventions
   :header-rows: 1
   :widths: 31 41 28

   * - Document pattern
     - Authoritative content
     - Applicability
   * - ``<component>_requirements.rst``
     - Normative functional and non-functional requirements, stable
       identifiers and references to parent requirements where applicable.
     - Required for each documented engineering component.
   * - ``<component>_design.rst``
     - Architecture, internal organization, dependencies, composition,
       operation flows, algorithms, timing and references to decision rationale.
     - Required for each documented engineering component.
   * - ``<component>_contract.rst``
     - Public or inter-component behavioral contract, preconditions,
       postconditions, invariants, lifecycle, errors and concurrency
       obligations.
     - Required for interfaces; used for other component boundaries
       where a contract is applicable.
   * - ``<component>_driver_contract.rst``
     - Concrete driver contract and hardware-specific guarantees, including
       specialization of an implemented interface contract.
     - Required for hardware drivers.
   * - ``<component>_hardware_configuration.rst``
     - Firmware-selected peripheral and GPIO allocation, clock sources,
       operating modes, resource constraints and board-level assumptions.
     - Required where a component owns or configures physical hardware
       resources; not required for hardware-independent interfaces.
   * - ``<component>_mathematical_model.rst``
     - Mathematical and numerical models, quantities, units, assumptions
       and relationships.
     - Optional; separate page when the model warrants it.

Small components may contain mathematical models directly in their design
document; further subdivision is permitted when justified. Do not create
empty hardware configuration or model pages merely for uniformity.

A requirements document defines what shall be satisfied. The contract specifies
observable guarantees and obligations implementing or refining applicable
requirements. The design explains how those guarantees are achieved. Hardware
configuration defines the selected firmware-facing resources and operating
settings. Documents shall cross-reference one another instead of duplicating
normative requirements with different identifiers.

HAL interfaces and hardware drivers
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

A hardware-independent interface and its concrete implementation are
separate documentation units. The interface contract shall not depend on
a particular microcontroller, vendor library, peripheral instance or RTOS.

The concrete driver contract shall reference the implemented interface
contract and preserve its observable guarantees. It may specialize behavior
within the permitted contract and define additional hardware-specific
requirements. Its configuration and design shall identify actual or proposed
hardware allocation, backend responsibilities and hardware-specific recovery.
Any unresolved deviation from the interface contract shall be recorded as
an implementation alignment finding, not silently accepted as a revised
interface requirement.

For example:

* ``design/hal/interface/serial/`` owns the Serial Port abstraction, contract,
  design and SP requirements. It has no hardware configuration document.
* ``design/hal/driver/uart/`` owns the concrete UART driver, contract, design,
  hardware configuration and derived UART requirements that reference
  applicable SP requirements.
* The communication functionality references the Serial Port contract and
  owns framing, message encoding/decoding and protocol behavior.

These responsibilities remain distinct even when one backend is the only
implementation currently available.

Firmware and other repositories
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

System-level architecture, electrical and mechanical hardware design,
ROS 2 software architecture and simulation architecture shall be maintained
in their respective repositories. The firmware shall reference external
documentation when necessary rather than duplicate it.

Firmware hardware configuration specifies resources and constraints
required for firmware operation. Board schematics, physical connector
assignments and electrical design remain authoritative in the applicable
hardware documentation. References and unresolved board assumptions shall
be identified.

API Documentation
-----------------

The C source and header files are the authoritative source for implemented
declarations, data types, parameters and source-level API descriptions.

Doxygen shall extract API information and generate documentation data.
Breathe shall integrate the resulting Doxygen XML into Sphinx. The
``api/`` directory shall contain lightweight integration and navigation
pages rather than manually reproduced declarations.

API pages may use Doxygen groups or file directives according to the
existing build configuration. Group-based organization is preferred when
several source files belong to one component.

The manually maintained component contract specifies intended observable
behavior, preconditions, postconditions, invariants, error semantics and
concurrency obligations. It is distinct from the generated reference for
the implemented API. API or design examples may illustrate usage without
becoming alternative authoritative declarations. Any inconsistency between
the contract and implementation shall be reviewed, not resolved by silently
changing the contract to match the code.

Verification Documentation
--------------------------

Verification documentation shall remain separate from design documentation.
It shall be organized by the component or integration scope being verified,
with interface verification distinct from driver verification where applicable
(for example, ``verification/serial_port/`` and ``verification/uart/``).

Each scope may contain a verification plan, test specification, traceability
matrix and verification report, according to its complexity. Requirement
identifiers shall reference canonical requirements in the relevant design
location. The plan specifies methods and acceptance criteria that demonstrate
the requirements; it shall not introduce undefined product requirements.

A planned test or mapped requirement is not evidence of successful execution.
Code review and mock results cannot establish physical hardware conformity
unless the relevant property is demonstrable by that method. Record the
applicable verification method, tested source revision, environment, results
and evidence. Distinguish planned, executed, passed, failed, blocked and
non-applicable objectives.

Traceability and Information Ownership
--------------------------------------

* Normative requirements shall be defined once at the appropriate design
  scope and retain stable identifiers.
* Architecture views shall describe system organization and reference
  applicable requirements and decisions.
* ADRs shall record the rationale for significant decisions rather than
  duplicate detailed design specifications.
* Contracts, configuration and design documents shall reference applicable
  requirements and ADRs and distinguish intended from implemented behavior.
* Derived requirements shall identify their parent requirements without
  changing the meaning or identifiers of the parent requirements.
* Verification plans and traceability matrices shall map verification
  objectives to requirement identifiers and acceptance criteria. Evidence
  shall record actual results.
* Generated API references shall reflect the source revision being documented.
* Stable Sphinx labels and cross-references shall connect related documents.
  Existing identifiers and labels shall be preserved during migration or
  explicitly mapped when a change is unavoidable.

For example, a Serial Port requirement specifies non-blocking raw-byte
transfer. A derived UART requirement specifies how the concrete polling
driver satisfies that guarantee under the selected hardware configuration.
The driver verification plan maps applicable SP and UART requirements to
host and target verification objectives.

An illustrative Sphinx reference to a requirement is:

.. code-block:: rst

   :ref:`PWM-CFG-001 <pwm-cfg-001>`

The reference assumes the corresponding label is defined at the canonical
requirement. Use existing labels where present; assign unique labels to
individual requirements when needed for direct linking.

Documentation may include contextual summaries of authoritative information
for comprehension, provided the source is identified and the summary does
not introduce competing requirements.

Navigation and Migration
------------------------

The root index shall expose design, decisions, verification, API and
getting-started documentation. The design index shall provide navigation by
architectural layer. Additional component or layer indexes may be introduced
when needed; an index is not mandatory in every physical directory.

During migration:

#. Move architecture and detailed component documents into the appropriate
   design scope, using the layer hierarchy.
#. Consolidate component requirements into their canonical requirements
   files and retain shared requirements at their common design scope.
#. Preserve existing ADRs, requirement IDs, Sphinx labels, verification
   objectives and historical evidence.
#. Update toctree entries, relative document paths, image paths and
   cross-references; remove obsolete duplicate navigation entries.
#. Review traceability between requirements, contracts, design, source and
   verification without treating relocation as verification.
#. Build the documentation using the project configuration; resolve broken
   links, duplicate labels and navigation warnings before adoption.

No parallel copy of a document shall be maintained merely to preserve its
old directory. If an externally published URL requires compatibility, use
an appropriate redirect or navigation stub rather than duplicate content.

Consequences
------------

Positive Consequences
~~~~~~~~~~~~~~~~~~~~~

* Clear information ownership and purpose for each documentation section.
* Improved navigation aligned with firmware architecture.
* Cohesive requirements, contracts, configuration and design within each
  component without merging their responsibilities.
* Explicit separation of interfaces and drivers improves backend
  substitution and portability.
* Reduced duplication of normative requirements, technical specifications
  and API declarations.
* Improved traceability between shared/interface requirements, derived
  driver requirements, architectural decisions and verification activities.
* Clear ownership across firmware and other Littlebot repositories.
* Incremental extension as firmware components evolve.
* Source-derived API documentation remains aligned with the documented
  implementation revision when generation succeeds.

Negative Consequences
~~~~~~~~~~~~~~~~~~~~~

* Initial migration requires moving documents, resolving information
  ownership and updating links.
* Shared requirements and cross-layer subsystem views require explicit
  ownership to avoid duplicate requirements or specifications.
* Component directories and layered navigation require maintenance as the
  architecture grows.
* Readers may need to consult multiple component documents, decisions and
  verification evidence to obtain complete engineering traceability.
* Stable Sphinx labels, cross-references and requirement identifiers require
  continuous maintenance.
* Cross-repository references require coordination when hardware
  specifications, system architecture or external interfaces change.
* Doxygen and Breathe remain dependencies of the integrated API build.
* Documentation and source changes require coordinated review when they
  affect requirements, interface behavior, design, configuration or decisions.

Related Decisions
-----------------

* Firmware Layered Architecture (foundational firmware ADR).
* Object-Oriented Design Emulation in C (ADR-002).
* Hardware Abstraction and Driver Interfaces (where applicable).
* PWM Driver Architecture and Resource Ownership (component-level ADR).

The exact references to other ADRs shall be reconciled with the project
catalogue before adoption.
