# Environmental Monitoring System
## Hardware Wiring and I²C Configuration

**Document:** Hardware Wiring and I²C Configuration  
**Project:** Environmental Monitoring System  
**Microcontroller:** Seeed Studio XIAO ESP32-C6  
**Framework:** ESP-IDF v5.2.6  
**Interface:** I²C  
**Status:** Initial hardware integration successful

---

## 1. Hardware Components

The initial hardware setup consists of:

| Component | Purpose |
|---|---|
| Seeed Studio XIAO ESP32-C6 | Main microcontroller |
| BMP280 breakout | Temperature and atmospheric pressure measurement |
| AHT20 breakout | Temperature and relative humidity measurement |
| USB-C cable | Power supply, firmware flashing and serial monitoring |

The BMP280 and AHT20 sensors share the same I²C bus.

The Raspberry Pi Zero W and XIAO nRF52840 are reserved for later project stages and are not currently connected to this setup.

---

## 2. ESP32-C6 Pin Configuration

The XIAO ESP32-C6 provides dedicated I²C pins:

| XIAO Pin | ESP32-C6 GPIO | Function |
|---|---:|---|
| D4 | GPIO22 | I²C SDA |
| D5 | GPIO23 | I²C SCL |
| 3V3 | — | 3.3 V power |
| GND | — | Ground |

The firmware uses the following configuration:

| Parameter | Value |
|---|---|
| I²C controller | I2C_NUM_0 |
| SDA | GPIO22 |
| SCL | GPIO23 |
| Clock frequency | 100 kHz |
| Communication protocol | I²C |
| Address range scanned | 0x08–0x77 |

---

## 3. Sensor Wiring

Both sensor modules are connected in parallel to the same I²C bus.

### 3.1 BMP280 Connections

| BMP280 Pin | XIAO ESP32-C6 |
|---|---|
| VCC / VIN | 3V3 |
| GND | GND |
| SDA / SDI | D4 / GPIO22 |
| SCL / SCK | D5 / GPIO23 |

The detected I²C address is `0x76`.

### 3.2 AHT20 Connections

| AHT20 Pin | XIAO ESP32-C6 |
|---|---|
| VCC / VIN | 3V3 |
| GND | GND |
| SDA | D4 / GPIO22 |
| SCL | D5 / GPIO23 |

The detected I²C address is `0x38`.

### 3.3 Shared I²C Bus

Both sensors use the same SDA and SCL signals.

```text
                 XIAO ESP32-C6
                +-------------+
                |             |
       3V3 -----| 3V3         |
       GND -----| GND         |
                |             |
       SDA -----| D4 / GPIO22 |------------------+
       SCL -----| D5 / GPIO23 |---------------+  |
                |             |               |  |
                +-------------+               |  |
                                              |  |
                       +----------------------+  |
                       |                         |
                 +-----------+             +-----------+
                 |  BMP280   |             |   AHT20   |
                 |           |             |           |
                 | VCC       |             | VCC       |
                 | GND       |             | GND       |
                 | SDA       |             | SDA       |
                 | SCL       |             | SCL       |
                 +-----------+             +-----------+
```

**Important:** The diagram represents the electrical connections, not the physical placement of the modules.

---

## 4. I²C Device Addresses

The I²C scanner successfully identified both sensors.

| Sensor | 7-bit I²C Address | Detection |
|---|---|---|
| AHT20 | 0x38 | Successful |
| BMP280 | 0x76 | Successful |

Both addresses are unique, so the two sensors can operate on the same I²C bus without an address conflict.

---

## 5. Electrical Considerations

The XIAO ESP32-C6 uses 3.3 V logic.

The following precautions apply:

- Use a common GND connection between the ESP32-C6 and both sensor modules.
- Verify that each breakout supports a 3.3 V supply before connecting its VCC/VIN pin.
- Do not apply 5 V signals to ESP32-C6 GPIO pins.
- Keep SDA and SCL wires reasonably short.
- Ensure that the I²C bus has appropriate pull-up resistors.
- Check whether the sensor breakout boards already contain pull-up resistors. Multiple parallel pull-ups can result in an excessively low effective resistance.

The firmware currently enables the ESP32-C6 internal I²C pull-ups. These are relatively weak and should not be considered a replacement for correctly sized external pull-ups where required.

---

## 6. Hardware Validation

An I²C scanner was implemented using the ESP-IDF I²C master driver.

The firmware initializes the I²C bus and scans the supported 7-bit address range from `0x08` to `0x77`.

### 6.1 Serial Monitor Results

The following output was observed:

```text
I (292) I2C_SCANNER: Environmental Monitor starting
I (302) gpio: GPIO[22]| InputEn: 1| OutputEn: 1| OpenDrain: 1| Pullup: 1
I (312) gpio: GPIO[23]| InputEn: 1| OutputEn: 1| OpenDrain: 1| Pullup: 1

I (322) I2C_SCANNER: I2C master initialized
I (322) I2C_SCANNER: SDA: GPIO22
I (332) I2C_SCANNER: SCL: GPIO23

I (432) I2C_SCANNER: Starting I2C scan...
I (432) I2C_SCANNER: Scanning addresses 0x08 - 0x77

I (432) I2C_SCANNER: Device detected at address: 0x38
I (442) I2C_SCANNER: Device detected at address: 0x76

I (442) I2C_SCANNER: --------------------------------
I (442) I2C_SCANNER: I2C scan completed
I (452) I2C_SCANNER: Devices found: 2
I (452) I2C_SCANNER: Timeout errors: 0
I (452) I2C_SCANNER: I2C scanner finished
```

### 6.2 Test Results

| Test | Expected Result | Actual Result | Status |
|---|---|---|---|
| ESP32-C6 boot | Successful startup | Successful | PASS |
| I²C master initialization | ESP_OK | Successful | PASS |
| SDA configuration | GPIO22 | GPIO22 | PASS |
| SCL configuration | GPIO23 | GPIO23 | PASS |
| AHT20 detection | 0x38 | 0x38 | PASS |
| BMP280 detection | 0x76 | 0x76 | PASS |
| I²C timeout errors | 0 | 0 | PASS |

### 6.3 Validation Conclusion

The initial hardware integration was successful.

Both sensor modules respond to I²C communication requests and are accessible through the ESP32-C6 I²C master controller.

This confirms:

- Correct I²C pin assignment.
- Successful I²C bus initialization.
- Successful sensor address detection.
- No address conflict between the two sensors.
- No timeout errors during the initial scan.

**Note:** Address detection confirms that the devices acknowledge I²C requests. It does not yet verify sensor identification registers, calibration data or measurement accuracy. These will be validated during individual driver implementation.

---

## 7. Current System Architecture

The initial hardware architecture is:

```text
       Environmental Monitoring System
                    |
             ESP32-C6 Node
                    |
               I²C Bus
              /       \
          BMP280     AHT20
              \       /
           Sensor Drivers
                    |
           Application Layer
                    |
          Serial Debug Output
```

The software will be organized into separate components:

- `sensor_bus`: I²C bus initialization and communication.
- `bmp280`: BMP280-specific register access and measurement compensation.
- `aht20`: AHT20-specific initialization and measurement handling.
- `main`: Application initialization and sensor orchestration.

The sensor drivers will be implemented in C, keeping hardware communication and sensor-specific logic separate from the application layer.

---

## 8. Next Development Steps

The next implementation tasks are:

1. Implement the BMP280 driver in C.
2. Read and verify the BMP280 chip ID (`0x58`).
3. Read the factory calibration coefficients.
4. Configure temperature and pressure measurements.
5. Implement the Bosch compensation algorithms.
6. Verify temperature and pressure readings.
7. Implement the AHT20 driver.
8. Introduce the application-level sensor abstraction.

---

## 9. References

- Seeed Studio XIAO ESP32-C6 Getting Started and Pin Map: https://wiki.seeedstudio.com/xiao_esp32c6_getting_started/
- Bosch BMP280 Datasheet: https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmp280-ds001.pdf

---

**Document status:** Initial hardware integration documented.  
**Last updated:** 2026-12-07.