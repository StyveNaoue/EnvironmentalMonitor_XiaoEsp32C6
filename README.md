
# Environmental Monitoring System

An embedded environmental monitoring application based on the ESP32-C6 and portable C drivers for the BMP280 and AHT20 sensors.

The project is designed to separate sensor-specific logic from MCU and SDK dependencies, allowing the same sensor drivers to be reused across different embedded platforms.

## Features

- Temperature and atmospheric pressure measurement using BMP280.
- Temperature and relative humidity measurement using AHT20.
- Portable C sensor drivers independent of a specific MCU SDK.
- Hardware abstraction layer (HAL) for I2C communication and timing.
- ESP-IDF platform adapter.
- Zephyr platform adapter planned for the nRF Connect SDK target.

## Hardware

Current development hardware:

- Seeed Studio XIAO ESP32-C6
- BMP280 temperature and pressure sensor
- AHT20 temperature and humidity sensor

### I2C connections

| Signal | XIAO ESP32-C6 |
|---|---|
| SDA | D4 / GPIO22 |
| SCL | D5 / GPIO23 |
| VCC | 3.3V |
| GND | GND |

Both sensors share the same I2C bus.

| Sensor | I2C address |
|---|---|
| BMP280 | 0x76 |
| AHT20 | 0x38 |

## Software architecture

The project follows a layered architecture:

1. **Application layer** – initializes the sensors and manages periodic measurements.
2. **Sensor driver layer** – implements sensor initialization, register access and measurement compensation.
3. **HAL interface** – defines the platform-independent hardware operations required by the drivers.
4. **Platform adapter** – implements the HAL using the selected SDK.
5. **Hardware** – physical sensors and MCU peripherals.

The sensor drivers do not directly depend on ESP-IDF, FreeRTOS or Zephyr APIs.

See [docs/architecture.md](docs/architecture.md) for details.

## Development platform

Current validated development target:

- Board: Seeed Studio XIAO ESP32-C6
- SDK: ESP-IDF v5.2.6
- Architecture: RISC-V, ESP32-C6

The Zephyr adapter is part of the portability work. Its hardware integration and build validation are still pending.

## Development status

| Component | Status |
|---|---|
| BMP280 portable driver | Implemented |
| AHT20 portable driver | Implemented |
| Common I2C HAL interface | Implemented |
| ESP-IDF adapter | Implemented and used on hardware |
| ESP32-C6 application | Built and flashed |
| Zephyr adapter | Implementation available; hardware validation pending |
| Automated driver tests | Pending |
| Long-duration reliability testing | Ongoing |

## Current observations

Both sensors are producing plausible and stable measurements on the ESP32-C6.

An intermittent BMP280 readiness timeout is still under investigation. It is currently reported as `SENSOR_ENOTREADY`.

See [docs/known-issues.md](docs/known-issues.md) for details.
