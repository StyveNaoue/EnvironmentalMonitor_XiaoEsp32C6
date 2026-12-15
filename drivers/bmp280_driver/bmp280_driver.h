#ifndef BMP280_H
#define BMP280_H

#include <stdbool.h>
#include <stdint.h>
#include "i2c_sensor.h"

#define BMP280_I2C_ADDRESS 0x76u /**< Default 7-bit I2C address of the BMP280. */

/** @brief Converted environmental readings from a BMP280. */
typedef struct {
    float temperature_c; /**< Temperature in degrees Celsius. */
    float pressure_hpa;  /**< Atmospheric pressure in hectopascals. */
} bmp280_data_t;

/** @brief Factory calibration coefficients read from the BMP280. */
typedef struct {
    uint16_t dig_T1; /**< Temperature compensation coefficient T1. */
    int16_t dig_T2;  /**< Temperature compensation coefficient T2. */
    int16_t dig_T3;  /**< Temperature compensation coefficient T3. */
    uint16_t dig_P1; /**< Pressure compensation coefficient P1. */
    int16_t dig_P2;  /**< Pressure compensation coefficient P2. */
    int16_t dig_P3;  /**< Pressure compensation coefficient P3. */
    int16_t dig_P4;  /**< Pressure compensation coefficient P4. */
    int16_t dig_P5;  /**< Pressure compensation coefficient P5. */
    int16_t dig_P6;  /**< Pressure compensation coefficient P6. */
    int16_t dig_P7;  /**< Pressure compensation coefficient P7. */
    int16_t dig_P8;  /**< Pressure compensation coefficient P8. */
    int16_t dig_P9;  /**< Pressure compensation coefficient P9. */
} bmp280_calibration_t;

/** @brief Runtime state and calibration data for a BMP280 instance. */
typedef struct {
    const sensor_i2c_t *bus;       /**< I2C callbacks used to communicate with the sensor. */
    uint8_t address;               /**< Configured 7-bit I2C address. */
    bool initialized;              /**< True after successful sensor initialization. */
    bmp280_calibration_t calibration; /**< Factory coefficients used for compensation. */
    uint8_t last_status;         /**< Last status byte read from the sensor. For debugging purposes. */
} bmp280_t;

/**
 * @brief Reset, identify, configure, and load calibration from a BMP280.
 * @param sensor Driver state to initialize.
 * @param bus Valid I2C callback interface.
 * @param address 7-bit I2C address; use BMP280_I2C_ADDRESS for the default.
 * @return SENSOR_OK on success, otherwise an argument, communication, ID,
 *         timeout, or calibration error.
 */
sensor_status_t bmp280_init(bmp280_t *sensor, const sensor_i2c_t *bus,
                            uint8_t address);

/**
 * @brief Read and compensate temperature and pressure from the BMP280.
 * @param sensor Successfully initialized BMP280 instance.
 * @param data Output structure for the readings.
 * @return SENSOR_OK on success, otherwise an argument, state, communication,
 *         timeout, or calibration error.
 */
sensor_status_t bmp280_read(bmp280_t *sensor, bmp280_data_t *data);

#endif
