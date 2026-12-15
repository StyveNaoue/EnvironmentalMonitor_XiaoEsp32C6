#include "aht20_driver.h"
#include <stddef.h>
#include <stdint.h>

#define CMD_STATUS        0x71u  /**< Command to read the AHT20 status byte. */
#define CMD_INITIALIZE    0xBEu  /**< Command prefix for sensor calibration setup. */
#define CMD_TRIGGER       0xACu  /**< Command prefix to start a measurement. */
#define STATUS_BUSY       0x80u  /**< Status bit set while a measurement is active. */
#define STATUS_CALIBRATED 0x08u  /**< Status bit set when calibration is enabled. */
#define I2C_TIMEOUT_MS    1000u /**< Maximum duration of one I2C transaction. */
#define MEAS_TIMEOUT_MS   150u  /**< Maximum time to wait for measurement readiness. */
#define POLL_INTERVAL_MS  5u    /**< Delay between readiness checks. */

/** @brief Read the AHT20 status register using its status command. */
static sensor_status_t read_status(aht20_t *s, uint8_t *status)
{
    uint8_t command = CMD_STATUS;
    return s->bus->write_read(s->bus->context, s->address,
                              &command, 1u, status, 1u, I2C_TIMEOUT_MS);
}

/** @brief Poll the AHT20 until its busy bit clears or the wait expires. */
static sensor_status_t wait_ready(aht20_t *s)
{
    uint8_t status = 0;
    uint32_t elapsed = 0;

    while (elapsed < MEAS_TIMEOUT_MS) {
        sensor_status_t rc = read_status(s, &status);
        if (rc != SENSOR_OK) return rc;
        if ((status & STATUS_BUSY) == 0u) return SENSOR_OK;
        s->bus->delay_ms(s->bus->context, POLL_INTERVAL_MS);
        elapsed += POLL_INTERVAL_MS;
    }
    return SENSOR_ETIMEOUT;
}

/** @brief Calculate the AHT20 CRC-8 over a response buffer. */
static uint8_t crc8(const uint8_t *data, size_t length)
{
    uint8_t crc = 0xFFu;

    for (size_t i = 0; i < length; ++i) {
        crc ^= data[i];
        for (unsigned bit = 0; bit < 8u; ++bit) {
            crc = (crc & 0x80u) ? (uint8_t)((crc << 1) ^ 0x31u)
                                : (uint8_t)(crc << 1);
        }
    }
    return crc;
}

sensor_status_t aht20_init(aht20_t *sensor, const sensor_i2c_t *bus,
                           uint8_t address, bool verify_crc)
{
    if (sensor == NULL || !sensor_i2c_is_valid(bus) || address > 0x7Fu)
        return SENSOR_EINVAL;

    sensor->bus = bus;
    sensor->address = address;
    sensor->verify_crc = verify_crc;
    sensor->initialized = false;

    bus->delay_ms(bus->context, 100u);

    uint8_t status = 0;
    sensor_status_t rc = read_status(sensor, &status);
    if (rc != SENSOR_OK) return rc;

    if ((status & STATUS_CALIBRATED) == 0u) {
        const uint8_t init_command[3] = { CMD_INITIALIZE, 0x08u, 0x00u };
        rc = bus->write(bus->context, address, init_command,
                        sizeof(init_command), I2C_TIMEOUT_MS);
        if (rc != SENSOR_OK) return rc;

        bus->delay_ms(bus->context, 10u);
        rc = read_status(sensor, &status);
        if (rc != SENSOR_OK) return rc;
        if ((status & STATUS_CALIBRATED) == 0u) return SENSOR_ENOTREADY;
    }

    sensor->initialized = true;
    return SENSOR_OK;
}

sensor_status_t aht20_read(aht20_t *sensor, aht20_data_t *data)
{
    if (sensor == NULL || data == NULL) return SENSOR_EINVAL;
    if (!sensor->initialized || !sensor_i2c_is_valid(sensor->bus))
        return SENSOR_ESTATE;

    const uint8_t trigger[3] = { CMD_TRIGGER, 0x33u, 0x00u };
    sensor_status_t rc = sensor->bus->write(
        sensor->bus->context, sensor->address,
        trigger, sizeof(trigger), I2C_TIMEOUT_MS);
    if (rc != SENSOR_OK) return rc;

    sensor->bus->delay_ms(sensor->bus->context, 80u);
    rc = wait_ready(sensor);
    if (rc != SENSOR_OK) return rc;

    uint8_t raw[7] = {0};
    rc = sensor->bus->read(sensor->bus->context, sensor->address,
                           raw, sizeof(raw), I2C_TIMEOUT_MS);
    if (rc != SENSOR_OK) return rc;

    if ((raw[0] & STATUS_BUSY) != 0u) return SENSOR_ENOTREADY;
    if (sensor->verify_crc && crc8(raw, 6u) != raw[6])
        return SENSOR_ECRC;

    uint32_t raw_humidity =
        ((uint32_t)raw[1] << 12) |
        ((uint32_t)raw[2] << 4) |
        ((uint32_t)raw[3] >> 4);

    uint32_t raw_temperature =
        (((uint32_t)raw[3] & 0x0Fu) << 16) |
        ((uint32_t)raw[4] << 8) |
        (uint32_t)raw[5];

    data->humidity_rh =
        ((float)raw_humidity * 100.0f) / 1048576.0f;
    data->temperature_c =
        ((float)raw_temperature * 200.0f / 1048576.0f) - 50.0f;

    return SENSOR_OK;
}
