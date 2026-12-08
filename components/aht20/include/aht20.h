#pragma once

#include "esp_err.h"
#include "driver/i2c_master.h"

#define AHT20_I2C_ADDRESS 0x38

typedef struct {
    float temperature_c;
    float humidity_rh;
} aht20_data_t;

esp_err_t aht20_init(i2c_master_bus_handle_t bus_handle);
esp_err_t aht20_read(aht20_data_t *data);