#include "sensor_bus.h"

#define SENSOR_I2C_PORT I2C_NUM_0 /**< ESP-IDF I2C controller used for the sensor bus. */
#define SENSOR_I2C_SDA  22        /**< GPIO number for I2C SDA. */
#define SENSOR_I2C_SCL  23        /**< GPIO number for I2C SCL. */

/**
 * @brief Initialize the shared I2C master bus.
 *
 * Configures I2C port 0 for 100 kHz communication on GPIO22 (SDA) and
 * GPIO23 (SCL), with glitch filtering and internal pull-ups enabled.
 *
 * @param bus_handle Output handle for the created I2C master bus.
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG for a null output, or an
 *         ESP-IDF I2C error from i2c_new_master_bus().
 */
esp_err_t sensor_bus_init(i2c_master_bus_handle_t *bus_handle)
{
    if (bus_handle == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    i2c_master_bus_config_t config = {
        .i2c_port = SENSOR_I2C_PORT,
        .sda_io_num = SENSOR_I2C_SDA,
        .scl_io_num = SENSOR_I2C_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    return i2c_new_master_bus(&config, bus_handle);
}