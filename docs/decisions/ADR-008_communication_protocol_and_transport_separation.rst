.. _adr_008:

ADR-008: Communication Protocol and Transport Separation
========================================================



:Status: Proposed
:Priority: High
:Scope: Littlebot firmware

Context
-------

Littlebot exchanges commands and status data with external software.
Its communication uses serialization such as nanopb and a message
framing mechanism above the underlying serial transport. A raw byte
stream does not provide message boundaries; partial reads and writes
can split frames at arbitrary positions.

Decision Drivers
----------------

* Independent evolution of serial hardware and message protocol.
* Correct processing of incremental binary streams.
* Separation of framing, serialization and command interpretation.
* Bounded memory usage and controlled recovery from malformed input.
* Ability to verify protocol logic without real UART hardware.

Considered Alternatives
-----------------------

* Frame messages inside the UART driver: convenient initially but
  couples a physical transport to a particular framing scheme.
* Treat each transport read as a complete message: incorrect for a
  byte stream and partial transfers.
* Separate protocol processing from transport: enables independent
  design and verification at the cost of explicit parser state.

Decision
--------

Adopt separate transport and protocol layers. SerialPort transfers raw
bytes, while the communication protocol is responsible for reconstructing
message boundaries, framing, message identification, encoding, decoding
and resynchronization. Application command handling consumes validated
messages instead of interpreting UART data directly.

::

   Application / communication service
                  |
                  v
   Protocol: framing + serialization
                  |
                  v
   SerialPort: raw byte stream
                  |
                  v
   TM4C123 UART backend

The transport is not responsible for interpreting application messages,
protocol delimiters, identifiers or nanopb fields.

Incremental Processing
----------------------

The protocol must accommodate fragmented and concatenated messages,
including partial transfers and no-progress operations. Receive parsing
retains only the state required to complete or reject a frame. Transmit
processing preserves the unaccepted suffix of a frame until progress is
reported or the configured recovery policy applies.

Message length bounds, buffering, framing delimiters, escaping or length
fields, integrity checks and parser state transitions belong to the
protocol design. If delimiters can occur inside encoded binary payloads,
the framing design must define an unambiguous representation.

Recovery and Scheduling
-----------------------

Protocol resynchronization and any retransmission policy are kept in
the protocol layer. A transport error with unknown transfer progress is
not automatically retried as though nothing happened. The protocol
defines how uncertain, malformed or incomplete frames are handled.

The communication task is responsible for scheduling the transport and
protocol interaction. The task-specific scheduling policy does not belong
in either the generic serial interface or the framing contract.

Consequences
------------

Positive Consequences
~~~~~~~~~~~~~~~~~~~~~

* Protocol can be tested using arbitrary stream fragmentation.
* Serial backends can be replaced without changing framing semantics.
* Binary serialization and message validation have clear ownership.
* Hardware-specific recovery and protocol recovery remain separate.

Negative Consequences
~~~~~~~~~~~~~~~~~~~~~

* Parser and transmission state require explicit design.
* Buffer bounds and malformed input handling increase verification effort.
* Changes to framing must be coordinated with external software.
* Transport errors may require higher-level resynchronization.

Related Decisions
-----------------

* :ref:`adr_006`.
* :ref:`adr_007`.
* :ref:`adr_014`.
* :ref:`adr_015`.

This ADR does not select a new frame format or wire protocol. Existing
protocol compatibility must be assessed before changing either.
