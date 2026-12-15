#ifndef AHT20_H
#define AHT20_H

#include <stdbool.h>
#include <stdint.h>
#include "i2c_sensor.h"

#define AHT20_I2C_ADDRESS 0x38u /**< Default 7-bit I2C address of the AHT20. */

/** @brief Converted environmental readings from an AHT20. */
typedef struct {
    float temperature_c; /**< Temperature in degrees Celsius. */
    float humidity_rh;   /**< Relative humidity in percent. */
} aht20_data_t;

/** @brief Runtime state for an AHT20 instance. */
typedef struct {
    const sensor_i2c_t *bus; /**< I2C callbacks used to communicate with the sensor. */
    uint8_t address;          /**< Configured 7-bit I2C address. */
    bool initialized;        /**< True after successful sensor initialization. */
    bool verify_crc;         /**< Whether to validate the response CRC byte. */
} aht20_t;

/**
 * @brief Initialize an AHT20 instance and ensure its calibration is enabled.
 * @param sensor Driver state to initialize.
 * @param bus Valid I2C callback interface.
 * @param address 7-bit I2C address; use AHT20_I2C_ADDRESS for the default.
 * @param verify_crc If true, reject measurement responses with an invalid CRC.
 * @return SENSOR_OK on success, otherwise an argument, communication, or
 *         readiness error.
 *
 * Some modules may not return a valid CRC byte. Disable verification only
 * when the module's CRC behavior has been confirmed.
 */
sensor_status_t aht20_init(aht20_t *sensor, const sensor_i2c_t *bus,
                           uint8_t address, bool verify_crc);

/**
 * @brief Trigger a measurement and read converted temperature and humidity.
 * @param sensor Successfully initialized AHT20 instance.
 * @param data Output structure for the readings.
 * @return SENSOR_OK on success, otherwise an argument, state, communication,
 *         timeout, readiness, or CRC error.
 */
sensor_status_t aht20_read(aht20_t *sensor, aht20_data_t *data);

#endif
