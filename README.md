# Door Locker Security System (Tiva C)

## Project Overview
This project implements a **distributed Door Lock Security System** based on the **TM4C123GH6PM (Tiva C)** microcontroller. The system mimics a real-world industrial application where the user interface is decoupled from the actuation and security logic.

The system consists of two independent Electronic Control Units (ECUs) communicating via a custom UART protocol:
1.  **HMI ECU (Human-Machine Interface):** Handles user input (Keypad, Potentiometer) and feedback (LCD, RGB LED).
2.  **Control ECU:** Manages secure data storage (EEPROM), door actuation (DC Motor), and the alarm system.

## Team Members
**Ain Shams University - Faculty of Engineering**
*Course: CSE322 - Introduction to Embedded Systems* 

| Contributors - Team Members |
|------|
| [Ibrahim Ahmed Abdelfattah](https://github.com/BimaAbf) |
| [Omar Ahmed Shaaban](https://github.com/Omar-Helwa) |
| [Esraa Mustafa Elhosini](https://github.com/esraa1000) |
| [John George Mikhael](https://github.com/John29-ki) |
| [Mohamed Tarek Elsayed](https://github.com/mo7amedmengasu) |
| [Nada Medhat Serour](https://github.com/nadaserour) |
| [Peter Maged Shokry](https://github.com/PeterArsanious2004) |
| [Rawan Hany Shaker](https://github.com/RawanHanyy) |
| [Renad Sameh Ibrahim](https://github.com/renadibrahim23) |
| [Salma Tamer Fathi](https://github.com/SalmaMoussa47) |
| [Sara Ahmed Swelam](https://github.com/saraswelam) |
| [Yousef Amr Said](https://github.com/Srxuw/) |

## Key Features
* **Layered Architecture:** Clear separation of MCAL, HAL, and Application layers.
* **Secure Authentication:** Passwords stored in internal EEPROM (Control ECU); not held in HMI memory.
* **Dual-ECU Communication:** UART communication (115200 bps) with custom frame start/end delimiters.
* **Security Lockdown:** System freezes and triggers an alarm (Buzzer) after 3 consecutive failed attempts .
* **Configurable Timeout:** Potentiometer input allows users to set the auto-lock timer (5-30 seconds).

## Hardware Pinout

### HMI ECU (User Interface)
| Component | Port/Pins | Function |
|-----------|-----------|----------|
| **Keypad Rows** | PA2 - PA5 | Digital Input (Pull-up) |
| **Keypad Cols** | PC4 - PC7 | Digital Output |
| **LCD (16x2)** | PB2, PB3 | I2C Communication (via PCF8574) |
| **UART Link** | PD6 (RX), PD7 (TX) | Inter-ECU Communication |
| **Potentiometer** | PE3 | ADC Input (Timeout Control) |
| **Status LED** | PF1, PF2, PF3 | Onboard RGB LED |


### Control ECU (Actuation & Logic)
| Component | Port/Pins | Function |
|-----------|-----------|----------|
| **DC Motor** | PWM Module 1 | Door Lock Mechanism (Gen 3) |
| **UART Link** | PD6 (RX), PD7 (TX) | Inter-ECU Communication |
| **Buzzer** | GPIO Output | Alarm System |


##  Project Structure
The repository is divided into two main ECU projects:

```text
ECU/
├── HMI_ECU/                  # Interface Board Code
│   ├── main.c                # Application Logic (Menu State Machine)
│   ├── keypad.c/h            # Keypad Driver
│   ├── lcd1602_i2c.c/h       # I2C LCD Driver
│   ├── potentiometer.c/h     # ADC Driver
│   ├── rgb_states.c/h        # LED State Manager
│   └── uart.c/h              # UART MCAL
│
└── CONTROL_ECU/              # Security Board Code
    ├── main.c                # Application Logic (Auth & Actuation)
    ├── HAL/                  # Hardware Abstraction Layer
    │   ├── motor.c/h         # DC Motor Control
    │   └── buzzer.c/h        # Alarm Control
    └── Service/              # Service Layer
        └── storage.c/h       # EEPROM Data Persistence
