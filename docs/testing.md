
# Testing Strategy

## Objective

Testing will verify the correctness of the portable sensor drivers independently of the target hardware and embedded SDK.

The testing strategy will cover driver functionality, HAL behavior, platform integration and hardware operation.

## Planned test levels

### 1. Host-based unit tests

The portable drivers will be tested on a host machine using a mock I2C interface.

The mock interface will simulate sensor register responses and measurement data.

Planned test cases:

- Successful sensor initialization.
- Invalid chip ID.
- Invalid arguments.
- I2C communication failures.
- Calibration data validation.
- Successful measurement.
- Sensor-not-ready timeout.
- Temperature and pressure compensation.
- Temperature and humidity conversion.
- AHT20 CRC validation.

### 2. HAL and platform integration tests

Verify that the platform adapters correctly implement the common HAL contract.

Tests should cover:

- I2C write operations.
- I2C read operations.
- Combined write/read operations.
- Repeated-start behavior.
- Delay implementation.
- Error-code mapping.

### 3. Hardware integration tests

Execute the application on the target hardware.

Verify:

- Successful sensor detection.
- Correct sensor initialization.
- Stable periodic measurements.
- Recovery after communication failures.
- Long-duration operation.

### 4. Regression tests

After driver or HAL modifications, rerun the host-based tests and hardware integration tests to ensure existing functionality is preserved.

## Current status

The ESP32-C6 application has been built and flashed successfully.

Both sensors are producing measurement data.

Automated driver unit tests and the complete regression test suite have not yet been integrated into the current application.
