# Wireless Smart Water Motor Automation System (Dual ESP32)

## Project Overview

Manual operation of water pumps can lead to tank overflow, water wastage, unnecessary electricity consumption, and potential motor damage due to dry running.

The **Wireless Smart Water Motor Automation System** is an automated water management solution built using two ESP32 DevKit V1 boards. It monitors the overhead tank water level and controls the pump wirelessly using **ESP-NOW communication**, eliminating the need for a Wi-Fi router or internet connection.

The system also incorporates multiple safety mechanisms, including sump water-level monitoring, wireless communication monitoring, maximum pump runtime protection, and sensor fault detection.

---

## Key Features

- **Wireless ESP-NOW Communication:** Enables low-latency, peer-to-peer communication between the tank monitoring unit and the motor control unit without requiring an internet connection or Wi-Fi router.
- **Automatic Water-Level Control:** Uses two float switches (LOW and HIGH) to automatically start the pump when the tank reaches a low water level and stop it when the tank becomes full.
- **Automatic Hysteresis Control:** Maintains the water level between predefined LOW and HIGH thresholds, preventing unnecessary pump switching.
- **Sump Dry-Run Protection:** An additional float switch monitors the water level in the sump. The pump is disabled when the sump water level becomes too low.
- **Wireless Signal Watchdog:** Automatically switches OFF the pump if heartbeat packets from the tank monitoring unit are not received for more than 5 seconds.
- **Maximum Runtime Protection:** Stops the pump if it operates continuously beyond the configured runtime limit (20 seconds in the demonstration configuration). A 30-second cooldown period prevents immediate restarting.
- **Sensor Plausibility Detection:** Identifies invalid combinations of float-switch states and disables pump operation when an inconsistent sensor condition is detected.
- **OLED Monitoring:** A 0.96-inch SSD1306 OLED display provides real-time information about tank water level, pump status, wireless connectivity, and fault conditions.
- **Audio Fault Alerts:** An active piezo buzzer generates different alert patterns to indicate specific system faults.

---

## Hardware Components

| S.No. | Component | Quantity |
|---|---|---:|
| 1 | ESP32 DevKit V1 | 2 |
| 2 | ZP4510 Plastic Float Switch | 3 |
| 3 | 5V Relay Module | 1 |
| 4 | 2N2222A NPN Transistor | 1 |
| 5 | 1 kΩ Base Resistor | 1 |
| 6 | 0.96-inch I2C OLED Display (SSD1306, 128 × 64) | 1 |
| 7 | Active Piezo Buzzer | 1 |
| 8 | Water Pump (AC/Submersible) | 1 |

---

## Pin Configuration

### 1. Tank Monitoring Unit (Transmitter ESP32)

| Component | ESP32 GPIO | Configuration |
|---|---|---|
| LOW Float Switch | GPIO 18 | INPUT_PULLUP |
| HIGH Float Switch | GPIO 19 | INPUT_PULLUP |
| Status LED | GPIO 2 | Onboard LED |

**Float Switch Operation:**
- LOW float: Indicates whether the water has reached the lower monitoring level.
- HIGH float: Indicates whether the water has reached the upper/full level.
- The transmitter periodically sends float-switch states and heartbeat packets to the receiver.

### 2. Motor Control Unit (Receiver ESP32)

| Component | ESP32 GPIO | Configuration |
|---|---|---|
| Pump Relay Driver | GPIO 23 | Relay driver control through 2N2222A |
| Sump Float Switch | GPIO 14 | INPUT_PULLUP |
| Active Buzzer (+) | GPIO 25 | Digital output |
| Status LED | GPIO 2 | Indicates pump status |
| OLED SDA | GPIO 21 | I2C Data |
| OLED SCL | GPIO 22 | I2C Clock |

**Sump Float Switch Operation:**
- `HIGH`: Sump water is available.
- `LOW`: Sump water is insufficient; pump operation is disabled.

*Note: The actual electrical HIGH/LOW readings of the float switches must be verified against their physical orientation and wiring.*

---

## Protection and Safety Mechanisms

The system incorporates multiple protection mechanisms to improve operational reliability.

| Protection Mechanism | Description |
|---|---|
| Sump Dry-Run Protection | Disables the pump when the sump water level is too low. |
| Wireless Signal Watchdog | Turns OFF the pump if no valid heartbeat is received for more than 5 seconds. |
| Maximum Runtime Cutoff | Stops continuous pump operation after the configured runtime limit of 20 seconds in demonstration mode. |
| Automatic Cooldown | Prevents the pump from restarting for 30 seconds after a runtime cutoff. |
| Sensor Fault Detection | Detects invalid float-switch combinations and disables pump operation. |

---

## Buzzer Alert Codes

The active piezo buzzer provides audible notifications for different fault conditions.

| Buzzer Pattern | Fault Condition |
|---|---|
| 2 Beeps | Sump water level too low (dry-run protection) |
| 3 Short Beeps | Tank float-switch plausibility fault |
| 3 Medium Beeps | Wireless communication lost for more than 5 seconds |
| 4 Beeps | Maximum continuous pump runtime exceeded |

---

## Required Libraries

Install the following libraries through the Arduino IDE Library Manager before uploading the Receiver firmware:

- **Adafruit GFX Library**
- **Adafruit SSD1306**

The following libraries are provided by the ESP32 Arduino Core:

- `WiFi.h`
- `esp_now.h`
- `esp_wifi.h`
- `Wire.h`

---

## Setup and Deployment

### 1. Verify ESP32 MAC Addresses

- Upload a MAC address identification sketch to both ESP32 boards.
- Obtain the Station (STA) MAC address of each board.
- Configure the receiver's MAC address in the Transmitter firmware.
- Configure the transmitter's MAC address in the Receiver firmware.

### 2. Configure the ESP-NOW Communication Channel

- Set both ESP32 boards to the same Wi-Fi channel.
- The demonstration configuration uses **Channel 1**.
- Ensure both devices use compatible ESP-NOW configurations.

### 3. Install Required Libraries

Install the Adafruit GFX and Adafruit SSD1306 libraries using the Arduino IDE Library Manager.

### 4. Upload the Firmware

- Upload the code inside the `Transmitter/` directory to the ESP32 installed near the overhead tank.
- Upload the code inside the `Receiver/` directory to the ESP32 installed near the motor control unit.

### 5. Power On and Test

- Power both ESP32 boards.
- Verify that ESP-NOW communication is established.
- Check the OLED display for tank-level and motor-status information.
- Test the LOW and HIGH float switches.
- Verify sump dry-run protection and the remaining fault-detection mechanisms.

---

## Repository Structure

```text
Wireless-Smart-Water-Motor/
│
├── Transmitter/
│   └── Transmitter.ino
│
├── Receiver/
│   └── Receiver.ino
│
└── README.md
```

### Transmitter
Responsible for:
- Monitoring the LOW and HIGH tank float switches.
- Reading the water-level conditions.
- Sending sensor data to the Receiver using ESP-NOW.
- Transmitting periodic heartbeat packets.
- Indicating transmitter activity through the onboard LED.

### Receiver
Responsible for:
- Receiving tank-level data through ESP-NOW.
- Monitoring the sump float switch.
- Controlling the water pump through the relay driver.
- Displaying system information on the OLED.
- Generating buzzer alerts for fault conditions.
- Implementing wireless watchdog, runtime cutoff, cooldown, and sensor fault protection.

---

## Project Objective

The primary objective of this project is to develop a reliable, wireless, and automated water management system that reduces water wastage, minimizes manual intervention, and improves pump protection through real-time monitoring and multiple safety mechanisms.

**Technologies Used:** Embedded C/C++, ESP32, ESP-NOW, Arduino IDE, I2C Communication, OLED Display, and Float-Switch-Based Water-Level Sensing.
