#ifndef SENSOR_BUS_H
#define SENSOR_BUS_H

#pragma once

#include "esp_err.h"
#include "driver/i2c_master.h"

/**
 * @brief Create the shared I2C master bus used by all sensors.
 *
 * @param bus_handle Output handle for the new I2C master bus.
 * @return ESP_OK on success, or an ESP-IDF I2C error otherwise.
 */
esp_err_t sensor_bus_init(i2c_master_bus_handle_t *bus_handle);

#endif