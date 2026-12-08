# Environmental Monitoring System
## Software and Technologies

- **C / C++** – Embedded drivers and application development
- **ESP-IDF 5.2.6** – Firmware development framework
- **FreeRTOS** – Real-time task management
- **I²C** – Sensor communication
- **Python** – Planned host-side testing and tooling
- **CMake** – Build system
- **Test** – Planned unit testing

# System Architecture

## 1. Overview

The Environmental Monitoring System uses an ESP32-C6 as its primary embedded controller.

Two I²C sensors provide environmental measurements:

- **BMP280:** Temperature and atmospheric pressure.
- **AHT20:** Temperature and relative humidity.

The software follows a modular architecture to separate hardware communication, sensor-specific logic and application functionality.

## 2. Hardware Architecture

```text
          XIAO ESP32-C6
                |
             I²C Bus
             /     \
         BMP280   AHT20
             \     /
          Sensor Data
```

## 3. Software Architecture

```text
          Application Layer
                 |
           Sensor Manager
                 |
          Sensor Interface
             /       \
       BMP280 Driver  AHT20 Driver
             \       /
             I²C Bus
                 |
             ESP32-C6
```

## 4. Software Components

| Component | Responsibility |
|---|---|
| `sensor_bus` | I²C initialization and communication |
| `bmp280` | BMP280 configuration and measurements |
| `aht20` | AHT20 configuration and measurements |
| `SensorManager` | Coordinates sensor operations |
| `main` | Application entry point and initialization |

Sensor drivers will be implemented in C. C++ will be introduced at the application level for interfaces, abstractions and sensor management.

## 5. Design Principles

- Separation of concerns.
- Modular and reusable sensor drivers.
- Hardware-independent sensor logic where practical.
- Error handling and logging.
- Testable software components.
- Clear interfaces between application and hardware layers.

## 6. Future Extensions

- Raspberry Pi Zero W integration as a Linux gateway.
- Python-based testing and data logging.
- MQTT communication.
- Unit and integration testing.
- Portability assessment using the XIAO nRF52840.

**Status:** Initial architecture defined; implementation is ongoing.