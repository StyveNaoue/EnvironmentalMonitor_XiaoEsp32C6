#pragma once

#include "esp_err.h"
#include "driver/i2c_master.h"

esp_err_t sensor_bus_init(i2c_master_bus_handle_t *bus_handle);