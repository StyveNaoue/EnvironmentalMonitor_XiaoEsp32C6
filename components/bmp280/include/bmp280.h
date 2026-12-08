#pragma once

#include <stdint.h>
#include "esp_err.h"
#include "driver/i2c_master.h"

#define BMP280_I2C_ADDRESS 0x76 /**< 7-bit I2C address of the BMP280 sensor. */

/** Compensated measurement values returned by the BMP280 driver. */
typedef struct {
    float temperature_c; /**< Temperature in degrees Celsius. */
    float pressure_hpa;  /**< Atmospheric pressure in hectopascals. */
} bmp280_data_t;

/**
 * @brief Initialize the BMP280 on an existing I2C master bus.
 * @param bus_handle Valid I2C master bus handle.
 * @return ESP_OK on success, or an ESP-IDF error otherwise.
 */
esp_err_t bmp280_init(i2c_master_bus_handle_t bus_handle);

/**
 * @brief Read and compensate one BMP280 temperature and pressure measurement.
 * @param data Output structure receiving the measured values.
 * @return ESP_OK on success, or an ESP-IDF error otherwise.
 */
esp_err_t bmp280_read(bmp280_data_t *data);