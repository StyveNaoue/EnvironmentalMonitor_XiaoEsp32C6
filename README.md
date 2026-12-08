# Environmental Monitoring System

An embedded environmental monitoring project built around the **Seeed Studio XIAO ESP32-C6**, featuring BMP280 and AHT20 sensors for temperature, atmospheric pressure, and relative humidity measurements.

The project focuses on modular embedded software development, low-level sensor drivers, hardware integration, and software testing using ESP-IDF.

## Hardware

| Component | Purpose |
|---|---|
| Seeed Studio XIAO ESP32-C6 | Main microcontroller |
| BMP280 | Temperature and atmospheric pressure |
| AHT20 | Temperature and relative humidity |
| Raspberry Pi Zero W | Planned Linux gateway and test host |
| Seeed Studio XIAO nRF52840 | Planned secondary hardware platform |

### I²C Configuration

Both sensors share the ESP32-C6 I²C bus.

| Signal | XIAO Pin | GPIO |
|---|---|---|
| SDA | D4 | GPIO22 |
| SCL | D5 | GPIO23 |

| Sensor | I²C Address |
|---|---|
| BMP280 | `0x76` |
| AHT20 | `0x38` |

## Software and Technologies

- **C / C++** – Embedded drivers and application development
- **ESP-IDF 5.2.6** – Firmware development framework
- **FreeRTOS** – Real-time task management
- **I²C** – Sensor communication
- **Python** – Planned host-side testing and tooling
- **CMake** – Build system
- **Test** – Planned unit testing

## Project Structure

```text
Environmental_Monitor/
├── components/
│   ├── bmp280/
│   ├── aht20/
│   └── sensor_bus/
├── docs/
│   ├── wiring.md
│   ├── architecture.md
│   └── decisions/
├── main/
│   ├── CMakeLists.txt
│   └── main.c
├── tests/
│   └── unit/
├── CMakeLists.txt
├── sdkconfig.defaults
└── README.md
```

## Getting Started

### Requirements

- macOS, Linux or Windows development environment
- Visual Studio Code with the ESP-IDF extension
- ESP-IDF v5.2.6
- Seeed Studio XIAO ESP32-C6
- BMP280 and AHT20 sensor modules

### Build and Flash

Configure the ESP32-C6 target:

```bash
idf.py set-target esp32c6
```

Build the firmware:

```bash
idf.py build
```

Flash the firmware and open the serial monitor:

```bash
idf.py -p PORT flash monitor
```

Replace `PORT` with the serial port of your ESP32-C6.

## Current Development Status

<badge color="success">I²C integration validated</badge>

- [x] ESP-IDF project setup
- [x] ESP32-C6 I²C master initialization
- [x] I²C scanner implementation
- [x] BMP280 detection (`0x76`)
- [x] AHT20 detection (`0x38`)
- [x] Initial hardware wiring documentation
- [ ] BMP280 driver implementation
- [ ] AHT20 driver implementation
- [ ] Sensor measurement and validation
- [ ] C++ application-level sensor abstraction
- [ ] Unit testing
- [ ] Raspberry Pi gateway integration
- [ ] nRF52840 portability assessment

## Project Goals

The main objectives are to:

- Develop reusable sensor drivers in C.
- Apply modular software architecture and separation of concerns.
- Introduce C++ abstractions for application-level components.
- Implement automated unit and integration testing.
- Explore embedded Linux integration and cross-platform portability.
- Establish a maintainable foundation for connected environmental monitoring.

## Documentation

- [Hardware Wiring and I²C Configuration](docs/wiring.md)
- [System Architecture](docs/architecture.md) *(planned)*

## License

TBD.