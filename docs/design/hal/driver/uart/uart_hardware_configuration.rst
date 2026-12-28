.. _uart-hardware-configuration:

TM4C123 UART Hardware Configuration
===================================

:Status: Source-reviewed configuration; board validation pending
:Target: TM4C123GH6PM / TivaWare
:Source baseline: refactoring_oop_emulation, 9fcc2ad5d51c2c351d759af322fd2e4546dfb90a

Hardware allocation
-------------------

The implementation fixes these resources in
``src/littlebot_hal/hardware_driver/uart_tm4c123_tivaware.c``. The public
configuration permits baud rate selection only.

.. list-table::
   :header-rows: 1
   :widths: 25 40 35

   * - Resource
     - Value / TivaWare symbol
     - Notes
   * - Peripheral
     - UART1 / UART1_BASE
     - Single fixed physical resource.
   * - UART clock gate
     - SYSCTL_PERIPH_UART1
     - Enable and check ready before access.
   * - GPIO port / clock gate
     - GPIO_PORTB_BASE / SYSCTL_PERIPH_GPIOB
     - Preserve other port users.
   * - Receive
     - PB0 / GPIO_PIN_0 / GPIO_PB0_U1RX
     - UART1 RX.
   * - Transmit
     - PB1 / GPIO_PIN_1 / GPIO_PB1_U1TX
     - UART1 TX.
   * - Clock selection
     - UART_CLOCK_PIOSC
     - Nominal 16 MHz PIOSC, independent of system clock.
   * - Clock parameter
     - UART_BACKEND_CLOCK_HZ = 16000000U
     - Passed to UARTConfigSetExpClk.
   * - Line format
     - UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE
     - 8N1.
   * - FIFO
     - UARTFIFOEnable
     - 16-byte hardware RX and TX FIFOs; no software buffer assumed.
   * - Transport
     - UARTCharGetNonBlocking / UARTCharPutNonBlocking
     - Polling; no IRQ/DMA configured.
   * - Flow control
     - None configured by this driver
     - No RTS/CTS pins allocated.
   * - Ready limit
     - UART_BACKEND_READY_LIMIT = 100000U
     - Bound on unsuccessful polls per resource, not microseconds.
   * - Baud
     - UartTm4c123Config.baud_rate
     - Runtime input; currently checked only for nonzero.

The device data sheet confirms the selected multiplexing and clock source.
Other UART1 alternate pins are outside this configuration. GPIOB is shared
with other devices (PB4/PB5 motor PWM in the inspected source); do not
disable the entire GPIO port or overwrite unrelated pins.

Clock and baud review
---------------------

UART selects the internal precision oscillator, nominally 16 MHz, and
passes that frequency to driverlib. The data sheet requires a run-mode
system clock of at least 9 MHz when PIOSC is used for UART. The inspected
main configures a nominal 80 MHz system clock; actual frequency and error
budget require target confirmation.

In normal 16x sampling, baud divisor BRD = UART clock / (16 * baud), with
1/64 fractional resolution. Confirm supported baud range, divisor calculation
and oversampling mode with the installed TivaWare and device data sheet.
Approve allowable baud and combined local/remote clock error prior to
implementation acceptance. Nonzero alone is not a complete baud check.

Illustration only: at 115200 baud and 16 MHz nominal clock, 16x sampling
gives BRD about 8.68056; quantization to 8 + 44/64 produces about 115108 baud
(-0.08 percent). This is not a fixed project baud or measured tolerance.
8N1 uses 10 bits per byte, so nominal 115200 baud is about 11520 bytes/s.
A 16-byte FIFO corresponds to roughly 1.39 ms of continuous traffic from
an empty FIFO. This is not a guaranteed polling deadline; occupancy,
scheduling, line rate and worst-case service latency must be considered.

Electrical and resource integration
-----------------------------------

The physical connector and peer device are not established by source.
Verify board revision/schematic, pin routing, common ground, crossed RX/TX,
compatible MCU-level UART voltage (not direct RS-232) and no contention.
Use appropriate level translation if needed.

.. list-table::
   :header-rows: 1

   * - Commissioning item
     - Evidence / open decision
   * - Board/connector
     - Board revision, pinout and verified UART1 routing.
   * - Peer interface
     - Wiring, voltage levels and ground.
   * - Ownership
     - GPIOB coexistence and exclusive UART1 allocation.
   * - Baud and clock
     - Approved baud/error budget, measured line bit period and 8N1.
   * - FIFO and polling
     - Burst/idle tests, worst-case service interval and loss behavior.
   * - TX completion
     - Busy through final character; verify no accepted TX is discarded.
   * - Errors
     - Receive errors, overrun and recovery.
   * - Integration
     - Binary loopback and partial transfers on target.

Target review remains pending. Alternative pins, interrupts, DMA, flow
control or board-specific defaults require explicit design/config revision.

References
----------

* Texas Instruments, `TM4C123GH6PM data sheet <https://www.ti.com/lit/ds/symlink/tm4c123gh6pm.pdf>`_:
  UART1 multiplexing, clock source, baud divider, FIFO, UARTDR errors and
  UARTFR BUSY.
* Installed TivaWare Peripheral Driver Library: SysCtlPeripheralEnable,
  SysCtlPeripheralReady, GPIOPinConfigure, GPIOPinTypeUART,
  UARTClockSourceSet, UARTConfigSetExpClk, UARTFIFOEnable, UARTBusy,
  UARTCharGetNonBlocking and UARTCharPutNonBlocking. Verify exact SDK
  revision and implementation before approval.
* :ref:`uart-driver-contract` and :ref:`uart-requirements`.
