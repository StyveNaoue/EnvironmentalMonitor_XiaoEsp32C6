
# Sensor Drivers

## BMP280

The BMP280 driver provides temperature and atmospheric pressure measurements.

### Device information

| Property | Value |
|---|---|
| I2C address | 0x76 |
| Chip ID | 0x58 |
| Interface | I2C |
| Temperature output | °C |
| Pressure output | hPa |

### Driver responsibilities

- Verify the BMP280 chip ID.
- Read factory calibration coefficients.
- Configure measurement and filtering parameters.
- Wait for measurement readiness.
- Read raw temperature and pressure values.
- Apply Bosch compensation algorithms.
- Return compensated measurements.

### Measurement structure

`bmp280_data_t`

- `temperature_c`: Temperature in degrees Celsius.
- `pressure_hpa`: Atmospheric pressure in hectopascals.

### Public API

- `bmp280_init()`
- `bmp280_read()`

The driver receives a sensor I2C interface and maintains its own device state.

## AHT20

The AHT20 driver provides temperature and relative humidity measurements.

### Device information

| Property | Value |
|---|---|
| I2C address | 0x38 |
| Interface | I2C |
| Temperature output | °C |
| Humidity output | %RH |

### Driver responsibilities

- Check sensor initialization and calibration status.
- Send measurement commands.
- Wait for measurement completion.
- Read raw measurement data.
- Validate CRC when enabled.
- Convert raw values into temperature and relative humidity.

### Measurement structure

`aht20_data_t`

- `temperature_c`: Temperature in degrees Celsius.
- `humidity_rh`: Relative humidity in percent.

### Public API

- `aht20_init()`
- `aht20_read()`

CRC verification is configurable. It should only be enabled when the sensor and breakout-board behavior have been verified.

## Driver instance management

Both drivers use per-instance state structures.

This avoids global sensor state and allows multiple instances of the same sensor type to be supported independently.

The application owns the lifetime of the HAL interface and the associated platform resources.
