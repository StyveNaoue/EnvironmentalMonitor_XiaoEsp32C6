
#include <stdbool.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "esp_err.h"

#include "driver/i2c_master.h"

#include "sensor_bus.h"
#include "bmp280.h"
#include "aht20.h"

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

    bool bmp280_ready = false;
    bool aht20_ready = false;

    ESP_LOGI(TAG, "Environmental Monitoring System starting");

    // Initialize the shared I2C bus once.
    esp_err_t err = sensor_bus_init(&bus_handle);

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2C initialization failed: %s",
                 esp_err_to_name(err));
        return;
    }

    ESP_LOGI(TAG, "I2C bus initialized");

    // Initialize BMP280 independently.
    err = bmp280_init(bus_handle);

    if (err == ESP_OK) {
        bmp280_ready = true;
        ESP_LOGI(TAG, "BMP280 ready");
    } else {
        ESP_LOGE(TAG, "BMP280 initialization failed: %s",
                 esp_err_to_name(err));
    }

    // Initialize AHT20 independently.
    err = aht20_init(bus_handle);

    if (err == ESP_OK) {
        aht20_ready = true;
        ESP_LOGI(TAG, "AHT20 ready");
    } else {
        ESP_LOGE(TAG, "AHT20 initialization failed: %s",
                 esp_err_to_name(err));
    }

    if (!bmp280_ready && !aht20_ready) {
        ESP_LOGE(TAG, "No sensors initialized successfully");
        return;
    }

    ESP_LOGI(TAG, "Starting periodic measurements");

    while (1) {
        ESP_LOGI(TAG, "--------------------------------");

        // BMP280: temperature and atmospheric pressure.
        if (bmp280_ready) {
            bmp280_data_t bmp_data = {0};

            err = bmp280_read(&bmp_data);

            if (err == ESP_OK) {
                ESP_LOGI(TAG,
                         "BMP280 | Temperature: %.2f C | "
                         "Pressure: %.2f hPa",
                         bmp_data.temperature_c,
                         bmp_data.pressure_hpa);
            } else {
                ESP_LOGE(TAG, "BMP280 measurement failed: %s",
                         esp_err_to_name(err));
            }
        }

        // AHT20: temperature and relative humidity.
        if (aht20_ready) {
            aht20_data_t aht_data = {0};

            err = aht20_read(&aht_data);

            if (err == ESP_OK) {
                ESP_LOGI(TAG,
                         "AHT20  | Temperature: %.2f C | "
                         "Humidity: %.2f %%RH",
                         aht_data.temperature_c,
                         aht_data.humidity_rh);
            } else {
                ESP_LOGE(TAG, "AHT20 measurement failed: %s",
                         esp_err_to_name(err));
            }
        }

        vTaskDelay(pdMS_TO_TICKS(MEASUREMENT_INTERVAL_MS));
    }
}
