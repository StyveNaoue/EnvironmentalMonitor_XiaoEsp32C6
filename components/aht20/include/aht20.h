#pragma once

#include "esp_err.h"
#include "driver/i2c_master.h"

#define AHT20_I2C_ADDRESS 0x38 /**< 7-bit I2C address of the AHT20 sensor. */

/** Compensated measurement values returned by the AHT20 driver. */
typedef struct {
    float temperature_c; /**< Temperature in degrees Celsius. */
    float humidity_rh;   /**< Relative humidity in percent. */
} aht20_data_t;

/**
 * @brief Initialize the AHT20 on an existing I2C master bus.
 * @param bus_handle Valid I2C master bus handle.
 * @return ESP_OK on success, or an ESP-IDF error otherwise.
 */
esp_err_t aht20_init(i2c_master_bus_handle_t bus_handle);

/**
 * @brief Trigger and read one compensated AHT20 measurement.
 * @param data Output structure receiving temperature and humidity.
 * @return ESP_OK on success, or an ESP-IDF I2C/state/error value otherwise.
 */
esp_err_t aht20_read(aht20_data_t *data);