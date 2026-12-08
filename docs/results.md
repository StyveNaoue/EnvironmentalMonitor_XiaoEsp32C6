# Test Results and Validation

## 1. Test Environment

- **Microcontroller:** Seeed Studio XIAO ESP32-C6
- **Framework:** ESP-IDF v5.2.6
- **Interface:** I²C
- **Clock Frequency:** 100 kHz
- **Test:** I²C device scanner

## 2. Test Results

| Test | Expected | Actual | Status |
|---|---|---|---|
| ESP32-C6 boot | Successful | Successful | PASS |
| I²C initialization | Successful | Successful | PASS |
| SDA configuration | GPIO22 | GPIO22 | PASS |
| SCL configuration | GPIO23 | GPIO23 | PASS |
| BMP280 detection | 0x76 | 0x76 | PASS |
| AHT20 detection | 0x38 | 0x38 | PASS |
| I²C timeout errors | 0 | 0 | PASS |

## 3. Observations

- Both sensors were detected on the shared I²C bus.
- No address conflicts were observed.
- No I²C timeout errors occurred.
- Communication was successfully established using the ESP32-C6 I²C master driver.

## 4. Conclusion

Initial hardware integration and I²C communication have been successfully validated.

Sensor identification, calibration data, measurement accuracy and driver functionality remain to be tested.

## 5. Next Tests

- Verify BMP280 chip ID and calibration registers.
- Implement and validate BMP280 measurements.
- Implement and validate AHT20 measurements.
- Compare sensor readings against reference measurements.
- Introduce automated unit and integration tests.

**Status:** Initial I²C validation completed.


## Sensor Driver Validation

### BMP280 Driver

- Sensor detected successfully (I²C address: `0x76`).
- Factory calibration coefficients loaded successfully.
- Temperature and pressure measurements are stable.
- Latest captured test:
  - Temperature: approximately 19.17–19.18 °C
  - Pressure: approximately 1006.11–1006.14 hPa
- Occasional read timeouts were observed during earlier extended tests. The driver remains unchanged pending further investigation.

**Status:** Operational. Further long-duration testing is recommended.

### AHT20 Driver

- Sensor detected successfully (I²C address: `0x38`).
- Initialization and calibration status confirmed (`0x18`).
- Temperature and relative humidity measurements are successfully retrieved.
- Latest captured test:
  - Temperature: approximately 18.99–19.03 °C
  - Relative humidity: approximately 50.85–50.94 %RH
- Measurement data is currently read as a seven-byte response.
- CRC verification is not yet successful: the seventh byte consistently returns `0xFF`, resulting in CRC mismatches.
- CRC mismatches are logged for diagnostic purposes but do not currently interrupt measurement processing.

**Status:** Operational with a pending CRC validation issue.

### Outstanding Work

- Identify why the AHT20 CRC byte is consistently received as `0xFF`.
- Verify the I²C read transaction and CRC response against the breakout board specifications.
- Enable CRC-based measurement validation once the issue is resolved.
- Perform extended stability tests for both sensors.