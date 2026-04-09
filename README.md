STM32F072 DC Motor Driver — PCB Design & Firmware: Aliou Tippett (2026)

Author: Aliou Tippett -- B.S. Computer Engineering (December 2026)

A full-stack embedded systems project — from schematic capture and PCB fabrication to validated bare-metal firmware. Designed, built, and tested independently.

Overview:
This project is a custom DC motor driver built around the STM32F072 microcontroller and an L298N H-bridge IC. The goal was to design a complete motor control system from the ground up — handling both the hardware design and the firmware — rather than relying on off-the-shelf modules.
The system implements a closed-loop PID speed controller using PWM output, I2C thermal monitoring via an onboard temperature sensor, DMA-driven ADC acquisition, and a UART command interface for real-time control and telemetry.

Features:

- Closed-loop PID motor speed control with tunable Kp, Ki, Kd gains
- DMA-driven ADC acquisition for low-overhead analog sensor reads
- I2C temperature monitoring for thermal-aware motor control
- UART command interface for real-time motor control and debug logging
- PWM output via STM32 hardware timers for precise motor drive signals
- Mixed 3.3V/5V logic interfacing between the MCU and the driver IC
- Full schematic capture and PCB layout in KiCAD

Hardware:
- STM32F072 (ARM Cortex-M0)

PCB Design:

Designed from scratch in KiCAD — schematic capture through PCB layout. Component selection based on datasheet cross-referencing for voltage, current, and logic-level compatibility. Mixed-voltage logic interfacing between STM32 and L298N. Fabricated and assembled, validated through full hardware bring-up


