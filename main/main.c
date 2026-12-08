
#include <stdint.h>
#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "driver/gpio.h"
#include "driver/i2c_master.h"

#include "esp_err.h"
#include "esp_log.h"

#define I2C_MASTER_PORT       I2C_NUM_0

#define I2C_MASTER_SDA        GPIO_NUM_22
#define I2C_MASTER_SCL        GPIO_NUM_23

#define I2C_MASTER_FREQ_HZ    100000

#define I2C_SCAN_FIRST_ADDR   0x08
#define I2C_SCAN_LAST_ADDR    0x77

#define I2C_PROBE_TIMEOUT_MS  50

static const char *TAG = "I2C_SCANNER";

static i2c_master_bus_handle_t i2c_bus_handle = NULL;


/**
 * @brief Initialize the ESP32-C6 I2C master bus.
 *
 * @return ESP_OK on success, otherwise an ESP-IDF error.
 */
static esp_err_t i2c_master_init(void)
{
    i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_MASTER_PORT,
        .sda_io_num = I2C_MASTER_SDA,
        .scl_io_num = I2C_MASTER_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    esp_err_t err = i2c_new_master_bus(
        &bus_config,
        &i2c_bus_handle
    );

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize I2C: %s",
                 esp_err_to_name(err));
        return err;
    }

    ESP_LOGI(TAG, "I2C master initialized");
    ESP_LOGI(TAG, "SDA: GPIO%d", I2C_MASTER_SDA);
    ESP_LOGI(TAG, "SCL: GPIO%d", I2C_MASTER_SCL);

    return ESP_OK;
}


/**
 * @brief Scan the valid 7-bit I2C address range.
 */
static void i2c_scan_bus(void)
{
    uint8_t detected_devices = 0;
    uint8_t timeout_errors = 0;

    ESP_LOGI(TAG, "Starting I2C scan...");
    ESP_LOGI(TAG, "Scanning addresses 0x%02X - 0x%02X",
             I2C_SCAN_FIRST_ADDR,
             I2C_SCAN_LAST_ADDR);

    for (uint8_t address = I2C_SCAN_FIRST_ADDR;
         address <= I2C_SCAN_LAST_ADDR;
         address++) {

        esp_err_t err = i2c_master_probe(
            i2c_bus_handle,
            address,
            I2C_PROBE_TIMEOUT_MS
        );

        if (err == ESP_OK) {
            ESP_LOGI(TAG, "Device detected at address: 0x%02X",
                     address);

            detected_devices++;

        } else if (err == ESP_ERR_NOT_FOUND) {
            // No device acknowledged this address.
            continue;

        } else if (err == ESP_ERR_TIMEOUT) {
            timeout_errors++;

            ESP_LOGW(TAG, "Timeout at address 0x%02X",
                     address);

        } else {
            ESP_LOGE(TAG,
                     "Probe error at 0x%02X: %s",
                     address,
                     esp_err_to_name(err));
        }
    }

    ESP_LOGI(TAG, "--------------------------------");

    ESP_LOGI(TAG, "I2C scan completed");
    ESP_LOGI(TAG, "Devices found: %u", detected_devices);
    ESP_LOGI(TAG, "Timeout errors: %u", timeout_errors);

    if (detected_devices == 0) {
        ESP_LOGW(TAG, "No I2C devices detected");
    }
}


/**
 * @brief Application entry point.
 */
void app_main(void)
{
    ESP_LOGI(TAG, "Environmental Monitor starting");

    ESP_ERROR_CHECK(i2c_master_init());

    vTaskDelay(pdMS_TO_TICKS(100));

    i2c_scan_bus();

    ESP_LOGI(TAG, "I2C scanner finished");
}
