.. _firmware_design:

Firmware Design
===============

This section describes the Littlebot firmware architecture and the detailed design of its subsystems
and components.

The documentation includes architectural organization, component interfaces, hardware peripheral
configuration, mathematical models, behavioral specifications and implementation strategies.

Hardware Abstraction Layer
--------------------------

Interfaces
~~~~~~~~~~

.. toctree::
   :maxdepth: 1

   hal/interface/serial/serial_port_design
   hal/interface/serial/serial_port_contract
   hal/interface/serial/serial_port_requirements
   hal/interface/motor/motor_interface_design
   hal/interface/motor/motor_interface_contract
   hal/interface/motor/motor_interface_requirements

Hardware Drivers
~~~~~~~~~~~~~~~~

.. toctree::
   :maxdepth: 1

   hal/driver/uart/uart_design
   hal/driver/uart/uart_driver_contract
   hal/driver/uart/uart_hardware_configuration
   hal/driver/uart/uart_requirements
   hal/driver/pwm/index
   hal/driver/motor/index
   hal/driver/encoder/index

Functionalities
---------------

Speed Controller
~~~~~~~~~~~~~~~~

.. toctree::
   :maxdepth: 1

   functionalities/speed_controller/speed_controller_design
   functionalities/speed_controller/speed_controller_contract
   functionalities/speed_controller/speed_controller_mathematical_model
   functionalities/speed_controller/speed_controller_requirements

RTOS
----

Wheel Task
~~~~~~~~~~

.. toctree::
   :maxdepth: 1

   rtos/wheel_task/wheel_task_design
   rtos/wheel_task/wheel_task_contract
   rtos/wheel_task/wheel_task_requirements