# Environmental Monitoring System

An embedded environmental monitoring project built around the **Seeed Studio XIAO ESP32-C6**, featuring BMP280 and AHT20 sensors for temperature, atmospheric pressure, and relative humidity measurements.

The project focuses on modular embedded software development, low-level sensor drivers, hardware integration, and software testing using ESP-IDF.

## Project Goals

The main objectives are to:

- Develop reusable sensor drivers in C.
- Apply modular software architecture and separation of concerns.
- Introduce C++ abstractions for application-level components.
- Implement automated unit and integration testing.
- Explore embedded Linux integration and cross-platform portability.
- Establish a maintainable foundation for connected environmental monitoring.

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


## Documentation

- [Hardware Wiring and I²C Configuration](docs/wiring.md)
- [Test Results](docs/results.md)
- [Architecture](docs/architecture.md)

## License

TBD.