#pragma once

#include <stdint.h>
#include "esp_err.h"
#include "driver/i2c_master.h"

#define BMP280_I2C_ADDRESS 0x76

typedef struct {
    float temperature_c;
    float pressure_hpa;
} bmp280_data_t;

esp_err_t bmp280_init(i2c_master_bus_handle_t bus_handle);
esp_err_t bmp280_read(bmp280_data_t *data);