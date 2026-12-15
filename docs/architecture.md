
# Software Architecture

## Overview

The Environmental Monitoring System uses a layered embedded software architecture.

The main objective is to keep sensor-specific functionality independent of the underlying MCU, hardware peripheral implementation and embedded SDK.

## Architecture layers

### 1. Application layer

Responsible for:

- Initializing the I2C peripheral.
- Configuring the platform-specific adapter.
- Initializing the BMP280 and AHT20 drivers.
- Scheduling periodic measurements.
- Handling sensor errors.
- Processing or forwarding measurement data.

This layer contains platform-specific application code where necessary.

### 2. Sensor driver layer

Contains the hardware-independent implementation of each sensor.

Current drivers:

- `bmp280_driver.c / bmp280_driver.h`
- `aht20_driver.c / aht20_driver.h`

Responsibilities:

- Sensor initialization.
- Register-level communication.
- Reading raw measurement data.
- Applying factory calibration and compensation algorithms.
- Returning standardized sensor status codes.

The sensor drivers must not include platform-specific headers such as ESP-IDF, FreeRTOS or Zephyr headers.

### 3. Hardware Abstraction Layer (HAL)

The HAL defines the hardware operations required by the sensor drivers.

The common I2C interface is defined in:

`components/sensor_hal/include/i2c_sensor.h`

It provides callbacks for:

- I2C write operations.
- I2C read operations.
- Combined I2C write/read operations.
- Millisecond delays.

The combined write/read operation must support a repeated-start condition where required by register-based sensor communication.

The HAL is an interface contract, not a sensor driver.

### 4. Platform adapters

Platform-specific implementations of the HAL are located under `platforms/`.

Current adapters:

- `platforms/esp_idf/`
- `platforms/zephyr/` --> Not implemented yet

The ESP-IDF adapter uses ESP-IDF I2C APIs and FreeRTOS timing functions.

The Zephyr adapter uses Zephyr I2C APIs and kernel timing functions.

Platform-specific initialization, peripheral configuration and resource management remain outside the portable sensor drivers.

## Data flow

Application
    |
    v
Sensor driver
    |
    v
Common HAL interface
    |
    +-------------------+
    |                   |
    v                   v
ESP-IDF adapter     Zephyr adapter
    |                   |
    v                   v
ESP32-C6 I2C         nRF52 I2C
    |                   |
    +---------+---------+
              |
              v
          I2C sensors

## Portability principles

- Sensor drivers must not depend on a particular MCU or SDK.
- Hardware operations must be accessed through the HAL.
- Sensor state must be maintained per driver instance.
- Platform-specific error codes must be translated into common sensor status codes.
- Sensor compensation algorithms must remain independent of the platform implementation.

## Error handling

The common error definitions are located in:

`components/sensor_hal/include/sensor_error.h`

The drivers use `sensor_status_t` instead of exposing platform-specific error codes.

This allows application code to handle sensor errors consistently across platforms.
