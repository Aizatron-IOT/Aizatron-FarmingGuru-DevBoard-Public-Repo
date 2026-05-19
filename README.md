# FarmingGuru Garden Controller

A compact and powerful ESP32-based smart garden automation controller designed for farming, greenhouse systems, irrigation control, and environmental monitoring.

The Farming Guru integrates sensor inputs, high-current transistor outputs, and an OLED display into a single embedded platform for smart agriculture and DIY farming automation.

---

## Features

### Hardware Features

- ESP32 microcontroller
- 0.96" OLED display (system status + sensor data)
- 8x 12V DC transistor outputs (low-side switching)
- Output indicator LEDs
- Power LED
- User (status) LED
- 3 dedicated sensor ports:
  - DHT11 (temperature & humidity)
  - Light sensor (LDR / analog input)
  - Soil moisture sensor (analog input)
- 12V power input
- On-board voltage regulation
- Programming header (external USB-to-serial required)

---

## Perfect For

- Smart irrigation systems
- Greenhouse automation
- Terrarium controller
- Hydroponics control systems
- Soil monitoring systems
- Environmental data logging
- Automated lighting control
- DIY farming projects
- IoT agriculture systems

---

# System Overview

The Farming Guru is designed as a modular agricultural controller:

- Sensors monitor environmental conditions
- ESP32 processes sensor data
- OLED displays real-time system information
- 12V outputs control pumps, valves, lights, and actuators (relay may be required)

---

## Output Channels

The system provides 8 transistor-driven 12V outputs for controlling external loads.

### Output Characteristics

- 12V DC switching (low-side transistor control)
- Maximum current per output: **0.5A**
- Total load depends on power supply capacity
- Each output has a dedicated indicator LED

### Output Overload
If any single load pulls more than 0.5A, it will automatically be disconnected via the on-board PTC Resetable Fuse. To reset the fuse, turn the output off or disconnect the load.

---

# Sensor Inputs

The Farming Guru includes dedicated sensor interfaces for plug-and-play agricultural monitoring.

## DHT11 Sensor Port

- Temperature sensing
- Humidity sensing
- Digital single-wire interface

## Light Sensor Port

- Analog GPIO port which can be use for light level measurement
- Used for day/night detection or greenhouse lighting control

## Soil Moisture Sensor Port

- Analog GPIO port which can be use for soil moisture measurement
- Ideal for irrigation automation

---

# OLED Display

The onboard OLED display can be used to provide real-time system feedback:

- Temperature & humidity
- Soil moisture levels
- Light intensity
- Output states
- System status

> Note: The demo code merely displays a splash screen and a bouncing line animation. You will need to modify the code in order to display sensor information on it.

---

# Power System

The device is powered from a **12V DC input**. It is recommended to use a power supply capable of providing **at least** 2A.

### Power Notes

- Main input: 12V DC
- Onboard regulation supplies ESP32 and sensors
- Output stage also runs from 12V rail

> ⚠️ IMPORTANT:  
Do not exceed the current rating of your power supply.  
Total system load includes all 8 outputs combined.

---

# GPIO Overview

The Farming Guru is designed with fixed-function sensor ports.

## GPIO Allocation (Demo Firmware)

| Function | GPIO | Notes |
|----------|------|------|
| OLED SDA | GPIO 21 | I2C Data (SSD1306 display) |
| OLED SCL | GPIO 22 | I2C Clock (SSD1306 display) |
| DHT11 Sensor | GPIO 4 | Digital sensor input |
| Light Sensor | GPIO 34 | ADC input (input only pin) |
| Soil Moisture Sensor | GPIO 35 | ADC input (input only pin) |
| Output 1 | GPIO 16 | 12V transistor output |
| Output 2 | GPIO 17 | 12V transistor output |
| Output 3 | GPIO 18 | 12V transistor output |
| Output 4 | GPIO 19 | 12V transistor output |
| Output 5 | GPIO 23 | 12V transistor output |
| Output 6 | GPIO 25 | 12V transistor output |
| Output 7 | GPIO 26 | 12V transistor output |
| Output 8 | GPIO 27 | 12V transistor output |
| Boot Button | GPIO 0 | Used for flashing mode |

> ⚠️ Note: GPIOs 34–39 are input-only ADC pins and are used for analog sensor readings.

---

# Demo Firmware Overview

The included demo firmware is designed as a **working agricultural control system example**, not a finished product.

It demonstrates the basic functionality of the board. You may modify the basic code to create your own custom controller.

---

## What The Demo Code Does

### 1. System Startup
- Initializes all GPIO outputs
- Starts OLED display and displays boot splash screen
- Loads sensor drivers (DHT11, ADC sensors)

---

### 2. OLED Display Output

The OLED shows a simple line bounce animation. This is done so that the demo code does not cause any OLED burn-in. You may modify the code to display sensor information, device status, etc.

The default demo includes a **basic splash screen + animation loop** to confirm display functionality.

---

### 3. Sensor Monitoring

The firmware continuously reads:

- Temperature & humidity from DHT11
- Analog soil moisture value
- Analog light sensor value

These values are currently:
- Printed to serial monitor
- Displayed on WebPage

---

### 4. Output Control System

All 8 transistor outputs are controlled in demo mode using simple on/off triggers via the webpage. 

Each output has:
- Dedicated GPIO control
- Status LED indicator
- Safe startup default (OFF state)

# Output System Behavior

Each output channel is designed for 12V loads such as:

- Water pumps
- Solenoid valves
- Grow lights
- Fans
- Irrigation relays (if required)

### Output Limits

- Max current per channel: **0.5A**
- Total system load depends on power supply rating

> ⚠️ If total output draw exceeds supply capacity, system instability or shutdown may occur.

---

# Custom Firmware Development

The Farming Guru is designed to be fully reprogrammable.

You are encouraged to:

- Replace demo logic entirely
- Build irrigation automation rules
- Add cloud dashboards
- Implement scheduling systems
- Create sensor-driven decision engines

## Hardware Awareness

When developing custom firmware:

- Do not reassign OLED I2C pins (GPIO 21/22)
- Avoid ADC-only pins for digital outputs
- Respect 0.5A per-output limit
- Ensure stable 12V power supply

## Supported Environments

- Arduino IDE
- PlatformIO
- ESP-IDF
- MicroPython

---

# How To Modify The Demo Firmware

The demo code is intentionally kept simple so you can extend it.

You can modify or replace it to add:

### Smart Farming Features
- Automatic irrigation based on soil moisture
- Day/night lighting control
- Temperature-based fan control
- Greenhouse climate automation

### Connectivity Features
- WiFi dashboard
- MQTT integration for cloud farming
- Home Assistant support
- Remote monitoring system

### Display Improvements
- Graph-based OLED data
- Real-time sensor dashboards
- Alert icons (low moisture, high temp, etc.)

## Modifying the demo firmware
1. Download the Demo code form the Github repo.
2. Open it in Arduino IDE.
3. Downlaod the necessary libraries.
4. Modify the code to your liking.

---

# Programming Behavior

The Farming Guru does NOT include onboard USB programming. It requires an external USB-to-Serial adapter.

### Programming Pins

- 5V
- TX
- RX
- GND
- IO0 (BOOT)

### Flash Process

1. Hold BOOT (IO0 low)
2. Reset board (EN toggle)
3. Release BOOT once in downlaod mode
4. Flash firmware via USB-to-Serial
5. Restart board normally after firmware upload has completed

---

# Safety Notes

- Never exceed 0.5A per output channel
- Ensure adequate ventilation for 12V loads
- Always protect inductive loads (flyback diodes recommended)
- Use weatherproof enclosure for outdoor deployment
- Ensure correct polarity on power input

---

# FarmingGuru Garden Controller

Built for agriculture. Designed for automation. Powered by ESP32.