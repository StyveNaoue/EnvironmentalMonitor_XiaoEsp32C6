
#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "esp_err.h"

#include "driver/i2c_master.h"

#include "sensor_bus.h"
#include "bmp280_driver.h"
#include "aht20_driver.h"
#include "sensor_i2c_espidf.h"

#define MEASUREMENT_INTERVAL_MS 2000 /**< Period between complete sensor measurement cycles, in milliseconds. */

/** ESP-IDF log tag used for all application messages. */
static const char *TAG = "ENV_MONITOR";

/**
 * @brief Initialize and run the environmental monitoring system.
 *
 * Initializes the shared I2C bus, initializes the BMP280 and AHT20 independently,
 * and repeatedly logs available sensor measurements. The application exits if the
 * I2C bus initialization fails or neither sensor initializes successfully.
 */
void app_main(void)
{
    i2c_master_bus_handle_t bus_handle = NULL;

    ESP_LOGI(TAG, "Environmental Monitoring System starting");

    // Initialize the shared I2C bus once.
    esp_err_t err = sensor_bus_init(&bus_handle);

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2C initialization failed: %s",
                 esp_err_to_name(err));
        return;
    }

    ESP_LOGI(TAG, "I2C bus initialized");

    sensor_i2c_espidf_device_t bmp_transport = {0};
    sensor_i2c_espidf_device_t aht_transport = {0};

    sensor_status_t rc = sensor_i2c_espidf_attach(
        &bmp_transport, bus_handle, BMP280_I2C_ADDRESS, 100000);
    if (rc != SENSOR_OK) {
        ESP_LOGE(TAG, "BMP280 transport attach failed: %d", (int)rc);
        goto cleanup;
    }

    rc = sensor_i2c_espidf_attach(
        &aht_transport, bus_handle, AHT20_I2C_ADDRESS, 100000);
    if (rc != SENSOR_OK) {
        ESP_LOGE(TAG, "AHT20 transport attach failed: %d", (int)rc);
        goto cleanup;
    }

    sensor_i2c_t bmp_bus = sensor_i2c_espidf_interface(&bmp_transport);
    sensor_i2c_t aht_bus = sensor_i2c_espidf_interface(&aht_transport);

    bmp280_t bmp = {0};
    aht20_t aht = {0};

    rc = bmp280_init(&bmp, &bmp_bus, BMP280_I2C_ADDRESS);
    if (rc != SENSOR_OK) {
        ESP_LOGE(TAG, "BMP280 initialization failed: %d", (int)rc);
        goto cleanup;
    }

    /*
     * CRC verification is disabled initially because the user's current
     * module returns 0xFF in byte 7. Enable after confirming the breakout's
     * CRC behavior.
     */
    rc = aht20_init(&aht, &aht_bus, AHT20_I2C_ADDRESS, false);
    if (rc != SENSOR_OK) {
        ESP_LOGE(TAG, "AHT20 initialization failed: %d", (int)rc);
        goto cleanup;
    }

    while (1) {
        bmp280_data_t bmp_data;
        aht20_data_t aht_data;

        rc = bmp280_read(&bmp, &bmp_data);
        if (rc == SENSOR_OK) {
            ESP_LOGI(TAG, "BMP280: %.2f C, %.2f hPa",
                     bmp_data.temperature_c, bmp_data.pressure_hpa);
        } else {
            ESP_LOGW(TAG, "BMP280 read failed: %d", (int)rc);
            ESP_LOGW(TAG,"BMP280 not ready: status=0x%02X", bmp.last_status);
        }

        rc = aht20_read(&aht, &aht_data);
        if (rc == SENSOR_OK) {
            ESP_LOGI(TAG, "AHT20: %.2f C, %.2f %%RH",
                     aht_data.temperature_c, aht_data.humidity_rh);
        } else {
            ESP_LOGW(TAG, "AHT20 read failed: %d", (int)rc);
        }

        vTaskDelay(pdMS_TO_TICKS(MEASUREMENT_INTERVAL_MS));
    }

cleanup:
    sensor_i2c_espidf_detach(&aht_transport);
    sensor_i2c_espidf_detach(&bmp_transport);
    if (bus_handle != NULL) {
        (void)i2c_del_master_bus(bus_handle);
    }
}
