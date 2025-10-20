# STM32 2-Axis Machine Control
This was my term project for the MTE 325 Embedded System course. I worked on writing firmware for an STM32-based 2-axis machine, with the aim of showcasing key skills such as ADC input mapping, GPIO interrupts, UART/SPI communication, software-based button debouncing, and structured peripheral configuration. 

# Overview 
The machine consists of a platform that can move along the X and Y axes. Using two potentiometers—one for each axis—the user can position the platform precisely on a 2D plane. Limit switches are placed at the ends of each axis to prevent damage to the motors or platform. When a switch is triggered, an interrupt handler sets a global flag to indicate that the axis limit has been reached, and the motor temporarily reverses direction to move away from the boundary.
<p align="center">
  <img src="images/block_diagram_2_axis_machine.png" alt="Block Diagram 2 Axis Machine">
</p>
<p align="center">
  <img src="images/machine_overview.jpg" alt="Block Diagram 2 Axis Machine">
</p>

# Authors and Acknowledgments
The source code for this project was adapted from the Microsteping Motor example for the Nucleo F401RE board provided by STM.
