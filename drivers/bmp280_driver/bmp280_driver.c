#include "bmp280_driver.h"
#include <stddef.h>
#include <stdint.h>

#define REG_ID           0xD0u  /**< Chip identification register. */
#define REG_RESET        0xE0u  /**< Soft-reset control register. */
#define REG_STATUS       0xF3u  /**< Conversion and measuring status register. */
#define REG_CTRL_MEAS    0xF4u  /**< Oversampling and operating-mode register. */
#define REG_CONFIG       0xF5u  /**< Standby, filter, and SPI configuration register. */
#define REG_PRESS_MSB    0xF7u  /**< First pressure ADC register; temperature follows. */
#define REG_CALIB_START  0x88u  /**< First register in the factory calibration block. */

#define CHIP_ID          0x58u  /**< Expected BMP280 chip identification value. */
#define RESET_VALUE      0xB6u  /**< Value that triggers a soft reset. */
#define I2C_TIMEOUT_MS   1000u  /**< Maximum duration of one I2C transaction. */
#define MEAS_TIMEOUT_MS  200u   /**< Maximum time to wait for measurement readiness. */
#define POLL_INTERVAL_MS 5u     /**< Delay between readiness checks. */

/** @brief Decode an unsigned 16-bit value from little-endian bytes. */
static uint16_t read_u16_le(const uint8_t *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

/** @brief Decode a signed 16-bit value from little-endian bytes. */
static int16_t read_s16_le(const uint8_t *p)
{
    return (int16_t)read_u16_le(p);
}

/** @brief Write one byte to a BMP280 register. */
static sensor_status_t write_reg(bmp280_t *s, uint8_t reg, uint8_t value)
{
    uint8_t tx[2] = { reg, value };
    return s->bus->write(s->bus->context, s->address, tx, sizeof(tx),
                         I2C_TIMEOUT_MS);
}

/** @brief Read a sequence of bytes starting at a BMP280 register. */
static sensor_status_t read_regs(bmp280_t *s, uint8_t reg,
                                 uint8_t *data, size_t length)
{
    if (data == NULL || length == 0u) return SENSOR_EINVAL;
    return s->bus->write_read(s->bus->context, s->address, &reg, 1u,
                              data, length, I2C_TIMEOUT_MS);
}

/** @brief Poll BMP280 status until conversion and measuring are inactive. */
static sensor_status_t wait_ready(bmp280_t *s)
{
    uint8_t status = 0;
    uint32_t elapsed = 0;
    s->last_status = 0;

    while (elapsed < MEAS_TIMEOUT_MS) {
        sensor_status_t rc = read_regs(s, REG_STATUS, &status, 1u);
        if (rc != SENSOR_OK) 
        {
            s->last_status = status;
            return rc;
        }

        s->last_status = status;

        if ((status & 0x09u) == 0u) 
        {
            return SENSOR_OK;
        }
        s->bus->delay_ms(s->bus->context, POLL_INTERVAL_MS);
        elapsed += POLL_INTERVAL_MS;
    }
    return SENSOR_ENOTREADY;
}

/** @brief Read and decode all factory temperature and pressure coefficients. */
static sensor_status_t read_calibration(bmp280_t *s)
{
    uint8_t raw[24];
    sensor_status_t rc = read_regs(s, REG_CALIB_START, raw, sizeof(raw));
    if (rc != SENSOR_OK) return rc;

    bmp280_calibration_t *c = &s->calibration;
    c->dig_T1 = read_u16_le(&raw[0]);
    c->dig_T2 = read_s16_le(&raw[2]);
    c->dig_T3 = read_s16_le(&raw[4]);
    c->dig_P1 = read_u16_le(&raw[6]);
    c->dig_P2 = read_s16_le(&raw[8]);
    c->dig_P3 = read_s16_le(&raw[10]);
    c->dig_P4 = read_s16_le(&raw[12]);
    c->dig_P5 = read_s16_le(&raw[14]);
    c->dig_P6 = read_s16_le(&raw[16]);
    c->dig_P7 = read_s16_le(&raw[18]);
    c->dig_P8 = read_s16_le(&raw[20]);
    c->dig_P9 = read_s16_le(&raw[22]);

    return c->dig_P1 == 0u ? SENSOR_ECALIBRATION : SENSOR_OK;
}

sensor_status_t bmp280_init(bmp280_t *sensor, const sensor_i2c_t *bus,
                            uint8_t address)
{
    if (sensor == NULL || !sensor_i2c_is_valid(bus) || address > 0x7Fu)
        return SENSOR_EINVAL;

    sensor->bus = bus;
    sensor->address = address;
    sensor->initialized = false;

    uint8_t id = 0;
    sensor_status_t rc = read_regs(sensor, REG_ID, &id, 1u);
    if (rc != SENSOR_OK) return rc;
    if (id != CHIP_ID) return SENSOR_EID;

    rc = write_reg(sensor, REG_RESET, RESET_VALUE);
    if (rc != SENSOR_OK) return rc;

    bus->delay_ms(bus->context, 10u);

    rc = wait_ready(sensor);
    if (rc != SENSOR_OK) return rc;

    rc = read_calibration(sensor);
    if (rc != SENSOR_OK) return rc;

    /* Standby 500 ms, IIR filter x4, SPI 3-wire disabled. */
    rc = write_reg(sensor, REG_CONFIG, 0x88u);
    if (rc != SENSOR_OK) return rc;

    /* Temperature x2, pressure x16, normal mode. */
    rc = write_reg(sensor, REG_CTRL_MEAS, 0x57u);
    if (rc != SENSOR_OK) return rc;

    bus->delay_ms(bus->context, 10u);
    sensor->initialized = true;
    return SENSOR_OK;
}

sensor_status_t bmp280_read(bmp280_t *sensor, bmp280_data_t *data)
{
    if (sensor == NULL || data == NULL) return SENSOR_EINVAL;
    if (!sensor->initialized || !sensor_i2c_is_valid(sensor->bus))
        return SENSOR_ESTATE;

    sensor_status_t rc = wait_ready(sensor);
    if (rc != SENSOR_OK) return rc;

    uint8_t raw[6];
    rc = read_regs(sensor, REG_PRESS_MSB, raw, sizeof(raw));
    if (rc != SENSOR_OK) return rc;

    int32_t adc_P = ((int32_t)raw[0] << 12) |
                    ((int32_t)raw[1] << 4) | ((int32_t)raw[2] >> 4);
    int32_t adc_T = ((int32_t)raw[3] << 12) |
                    ((int32_t)raw[4] << 4) | ((int32_t)raw[5] >> 4);

    const bmp280_calibration_t *c = &sensor->calibration;

    int64_t tvar1 =
        (((int64_t)adc_T >> 3) - ((int64_t)c->dig_T1 << 1)) *
        (int64_t)c->dig_T2 >> 11;

    int64_t tdelta = ((int64_t)adc_T >> 4) - c->dig_T1;
    int64_t tvar2 =
        (((tdelta * tdelta) >> 12) * c->dig_T3) >> 14;

    int32_t t_fine = (int32_t)(tvar1 + tvar2);
    int32_t temperature_x100 = (t_fine * 5 + 128) >> 8;
    data->temperature_c = (float)temperature_x100 / 100.0f;

    /*
     * Bosch BMP280 64-bit pressure compensation.
     * Output is Q24.8 pressure in Pa.
     */
    int64_t pvar1 = (int64_t)t_fine - 128000;
    int64_t pvar2 = pvar1 * pvar1 * (int64_t)c->dig_P6;

    pvar2 += pvar1 * (int64_t)c->dig_P5 * 131072LL;
    pvar2 += (int64_t)c->dig_P4 * 34359738368LL;

    pvar1 = ((pvar1 * pvar1 * (int64_t)c->dig_P3) >> 8) +
            (pvar1 * (int64_t)c->dig_P2 * 4096LL);

    pvar1 = (((1LL << 47) + pvar1) * (int64_t)c->dig_P1) >> 33;
    if (pvar1 == 0) return SENSOR_ECALIBRATION;

    int64_t pressure =
        ((((int64_t)1048576 - adc_P) * (1LL << 31) - pvar2) * 3125LL) /
        pvar1;

    pvar1 = ((int64_t)c->dig_P9 *
             ((pressure >> 13) * (pressure >> 13))) >> 25;
    pvar2 = ((int64_t)c->dig_P8 * pressure) >> 19;

    pressure = ((pressure + pvar1 + pvar2) >> 8) +
               ((int64_t)c->dig_P7 * 16LL);

    data->pressure_hpa = (float)pressure / 25600.0f;
    return SENSOR_OK;
}
