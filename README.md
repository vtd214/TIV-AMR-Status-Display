# TIV | AMR Status Display

![Version](https://img.shields.io/badge/version-3.0.0-blue)
![ESP32](https://img.shields.io/badge/MCU-ESP32-red)
![PlatformIO](https://img.shields.io/badge/PlatformIO-Arduino-orange)
![ROS2](https://img.shields.io/badge/ROS2-Humble-blue)
![Display](https://img.shields.io/badge/LCD-480x320-green)

## Overview

TIV AMR Status Display is an independent touchscreen
human-machine interface (HMI) developed for the TIV
Autonomous Mobile Robot.

The system uses an ESP32 microcontroller and a
3.5-inch SPI TFT LCD to display robot telemetry,
motion status and system diagnostics.

The display communicates with the main computer
through USB Serial and operates independently
from the primary 7-inch control interface.

## Features

- Industrial dark-theme dashboard
- 480 x 320 touchscreen interface
- Battery and linear velocity monitoring
- Four-wheel motor RPM monitoring
- System diagnostics
- Automatic AMR RUNNING full-screen mode
- Linear and angular motion detection
- Running animation
- Low battery warning
- System fault indication
- Serial connection timeout detection
- Persistent display settings
- Cyan and Purple themes
- Ubuntu telemetry simulator
- ROS 2 odometry bridge

## Hardware

| Component | Specification |
|-----------|---------------|
| MCU | ESP32-WROOM-32 |
| Display | 3.5-inch RPi Display |
| Resolution | 480 x 320 |
| LCD driver | ILI9486 |
| Touch controller | XPT2046 |
| Interface | SPI |
| Serial baudrate | 115200 |
| Main computer | Raspberry Pi 4 |
| ROS distribution | ROS 2 Humble |

## System Architecture

```mermaid
flowchart TD
    STM32[STM32F401 Controller]
    PI[Raspberry Pi 4 / ROS 2]
    MAIN[7-inch Main Control GUI]
    ESP[ESP32 Status Controller]
    LCD[3.5-inch Touchscreen]
    SIM[Ubuntu AMR Simulator]

    STM32 --> PI
    PI -->|HDMI| MAIN
    PI -->|USB Serial| ESP
    SIM -.->|Development USB Serial| ESP
    ESP -->|SPI| LCD
```

## Repository Structure

```text
TIV-AMR-Status-Display/
├── platformio.ini
├── README.md
├── CHANGELOG.md
├── .gitignore
├── src/
│   └── main.cpp
├── include/
│   └── telemetry.h
├── tools/
│   ├── amr_simulator.py
│   └── ros2_display_bridge.py
├── docs/
│   ├── WIRING.md
│   └── PROTOCOL.md
└── images/
```

## Firmware Build

Requirements:

- PlatformIO Core
- ESP32 Arduino Framework
- TFT_eSPI 2.5.43

Build the firmware:

```bash
pio run
```

Upload to ESP32:

```bash
pio run -t upload --upload-port /dev/ttyUSB0
```

Serial monitor:

```bash
pio device monitor -p /dev/ttyUSB0 -b 115200
```

## Ubuntu Simulator

Install dependencies:

```bash
sudo apt install python3-serial python3-tk
```

Run the simulator:

```bash
python3 tools/amr_simulator.py
```

The simulator supports:

- Battery percentage
- Linear velocity
- Angular velocity
- Four independent motor RPM values
- RUN / ROTATE / STOP
- AUTO / MANUAL mode
- Fault simulation
- Heartbeat interruption

Close the serial monitor before connecting
the simulator.

## ROS 2 Integration

Run on Raspberry Pi:

```bash
source /opt/ros/humble/setup.bash

python3 tools/ros2_display_bridge.py \
    --port /dev/ttyUSB0 \
    --odom-topic /odom
```

The bridge reads odometry data and sends
telemetry to the ESP32.

It does not publish motion commands.

The actual serial device and ROS 2 topic
must be verified on the robot.

Battery, motor RPM and hardware diagnostics
require additional telemetry sources.

## Rendering Strategy

The firmware uses direct LCD drawing with a
display cache to update only changed regions.

TFT Sprite rendering is disabled because
display corruption was observed during testing
with the current ILI9486 RPi display configuration.

## Development Status

- [x] LCD hardware bring-up
- [x] Touchscreen calibration
- [x] Dashboard implementation
- [x] USB Serial communication
- [x] Ubuntu simulator
- [x] Persistent display settings
- [x] Display rendering fix
- [x] Firmware build and upload
- [ ] Complete hardware acceptance checklist
- [ ] Raspberry Pi integration
- [ ] Real robot telemetry integration
- [ ] Full robot validation
- [ ] Automatic startup service

## Documentation

- [Hardware Wiring](docs/WIRING.md)
- [Serial Protocol](docs/PROTOCOL.md)
- [Changelog](CHANGELOG.md)

## Project

TIV Autonomous Mobile Robot

Independent Status Display Module

Current firmware: V3.0 STABLE

This display is a monitoring interface, not
a safety-rated robot control system.

## Gallery

TIV AMR Status Display - Hardware and interface testing.

<table>
  <tr>
    <td width="50%"><img src="images/1ba2f174-8a9a-46a2-a676-f1efb377f13d.jpeg" width="100%"></td>
    <td width="50%"><img src="images/3bd17282-952e-4b56-b689-1dcdca661f30.jpeg" width="100%"></td>
  </tr>
  <tr>
    <td width="50%"><img src="images/4bcab97c-d4fd-4ac9-86d0-0830660b22c6.jpeg" width="100%"></td>
    <td width="50%"><img src="images/95fcd247-664b-4e21-9bd5-2090f83f2c77.jpeg" width="100%"></td>
  </tr>
  <tr>
    <td width="50%"><img src="images/a005114b-78de-4585-b6c8-c7aaf42491f8.jpeg" width="100%"></td>
    <td width="50%"><img src="images/af962c5f-276a-42eb-9126-fdc63a01165c.jpeg" width="100%"></td>
  </tr>
</table>
