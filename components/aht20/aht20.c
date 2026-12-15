
#include "aht20.h"

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define AHT20_CMD_STATUS        0x71 /**< Command used to read the status byte. */
#define AHT20_CMD_INITIALIZE    0xBE /**< Calibration-initialization command. */
#define AHT20_CMD_TRIGGER       0xAC /**< Measurement-trigger command. */

#define AHT20_STATUS_BUSY       0x80 /**< Status-bit mask indicating a busy conversion. */
#define AHT20_STATUS_CALIBRATED 0x08 /**< Status-bit mask indicating calibration is enabled. */

#define AHT20_TIMEOUT_MS        1000 /**< Timeout for AHT20 I2C transactions. */
#define AHT20_MEAS_TIMEOUT_MS   150  /**< Maximum wait for a triggered conversion. */

/** ESP-IDF log tag used for all AHT20 driver messages. */
static const char *TAG = "AHT20";

static i2c_master_dev_handle_t s_device = NULL;
static bool s_initialized = false;


/**
 * @brief Read the AHT20 status byte.
 * @param status Output status byte.
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG for invalid state, or an I2C error.
 */
static esp_err_t aht20_read_status(uint8_t *status)
{
    if (s_device == NULL || status == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t command = AHT20_CMD_STATUS;

    return i2c_master_transmit_receive(
        s_device,
        &command,
        1,
        status,
        1,
        AHT20_TIMEOUT_MS
    );
}


/**
 * @brief Transmit an AHT20 command or command sequence.
 * @param command Pointer to command bytes.
 * @param length Number of command bytes.
 * @return ESP_ERR_INVALID_ARG for invalid arguments, or the I2C transaction result.
 */
static esp_err_t aht20_write_command(
    const uint8_t *command,
    size_t length)
{
    if (s_device == NULL || command == NULL || length == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    return i2c_master_transmit(
        s_device,
        command,
        length,
        AHT20_TIMEOUT_MS
    );
}


/**
 * @brief Calculate AHT20 CRC-8 over a data block.
 *
 * Uses polynomial 0x31 and initial value 0xFF.
 *
 * @param data Bytes over which to calculate the CRC.
 * @param length Number of bytes.
 * @return Calculated CRC-8 value.
 */
static uint8_t aht20_crc8(
    const uint8_t *data,
    size_t length)
{
    uint8_t crc = 0xFF;

    for (size_t i = 0; i < length; i++) {
        crc ^= data[i];

        for (int bit = 0; bit < 8; bit++) {
            if (crc & 0x80) {
                crc = (uint8_t)((crc << 1) ^ 0x31);
            } else {
                crc <<= 1;
            }
        }
    }

    return crc;
}


/**
 * @brief Wait until the AHT20 busy bit clears.
 * @param timeout_ms Maximum wait time in milliseconds.
 * @return ESP_OK when ready, ESP_ERR_TIMEOUT on timeout, or an I2C error.
 */
static esp_err_t aht20_wait_ready(uint32_t timeout_ms)
{
    uint32_t elapsed_ms = 0;

    while (elapsed_ms < timeout_ms) {
        uint8_t status = 0;

        esp_err_t err = aht20_read_status(&status);

        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Status read failed: %s",
                     esp_err_to_name(err));
            return err;
        }

        if ((status & AHT20_STATUS_BUSY) == 0) {
            return ESP_OK;
        }

        vTaskDelay(pdMS_TO_TICKS(5));
        elapsed_ms += 5;
    }

    ESP_LOGE(TAG, "Sensor remained busy");
    return ESP_ERR_TIMEOUT;
}


/**
 * @brief Initialize the AHT20 device and enable calibration.
 *
 * Adds the sensor to the I2C bus, waits for power-up, reads its status,
 * and sends the initialization command if calibration is not enabled.
 *
 * @param bus_handle I2C master bus handle.
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG for a null bus, or an ESP-IDF error.
 */
esp_err_t aht20_init(i2c_master_bus_handle_t bus_handle)
{
    if (bus_handle == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (s_initialized) {
        return ESP_OK;
    }

    const i2c_device_config_t dev_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = AHT20_I2C_ADDRESS,
        .scl_speed_hz = 100000,
    };

    esp_err_t err = i2c_master_bus_add_device(
        bus_handle,
        &dev_config,
        &s_device
    );

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to add I2C device: %s",
                 esp_err_to_name(err));
        return err;
    }

    /* Allow the sensor to power up. */
    vTaskDelay(pdMS_TO_TICKS(100));

    uint8_t status = 0;

    err = aht20_read_status(&status);

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Initial status read failed: %s",
                 esp_err_to_name(err));
        goto init_error;
    }

    ESP_LOGI(TAG, "Initial status: 0x%02X", status);

    /* Initialize calibration if required. */
    if ((status & AHT20_STATUS_CALIBRATED) == 0) {

        ESP_LOGI(TAG, "Initializing sensor calibration");

        const uint8_t init_command[] = {
            AHT20_CMD_INITIALIZE,
            0x08,
            0x00
        };

        err = aht20_write_command(
            init_command,
            sizeof(init_command)
        );

        if (err != ESP_OK) {
            goto init_error;
        }

        vTaskDelay(pdMS_TO_TICKS(10));

        err = aht20_read_status(&status);

        if (err != ESP_OK) {
            goto init_error;
        }

        if ((status & AHT20_STATUS_CALIBRATED) == 0) {
            ESP_LOGE(TAG, "AHT20 calibration not enabled");
            err = ESP_ERR_INVALID_RESPONSE;
            goto init_error;
        }
    }

    s_initialized = true;

    ESP_LOGI(TAG, "AHT20 initialized successfully");

    return ESP_OK;

init_error:

    ESP_LOGE(TAG, "Initialization failed: %s",
             esp_err_to_name(err));

    if (s_device != NULL) {
        i2c_master_bus_rm_device(s_device);
        s_device = NULL;
    }

    s_initialized = false;

    return err;
}


/**
 * @brief Trigger an AHT20 measurement and retrieve compensated values.
 *
 * Reads six data bytes plus the reported CRC byte, logs CRC mismatches, and
 * converts 20-bit raw humidity and temperature values to engineering units.
 *
 * @param data Output structure for humidity and temperature.
 * @return ESP_OK on success, or an ESP-IDF I2C/state/error value otherwise.
 */
esp_err_t aht20_read(aht20_data_t *data)
{
    if (data == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (!s_initialized || s_device == NULL) {
        ESP_LOGE(TAG, "Sensor is not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    ESP_LOGI(TAG, "Starting measurement");

    /*
     * Measurement command:
     * 0xAC = trigger measurement
     * 0x33 = parameter 1
     * 0x00 = parameter 2
     */
    const uint8_t measure_command[] = {
        AHT20_CMD_TRIGGER,
        0x33,
        0x00
    };

    esp_err_t err = aht20_write_command(
        measure_command,
        sizeof(measure_command)
    );

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Measurement command failed: %s",
                 esp_err_to_name(err));
        return err;
    }

    /* Allow time for measurement conversion. */
    vTaskDelay(pdMS_TO_TICKS(80));

    /* Confirm that measurement is complete. */
    err = aht20_wait_ready(AHT20_MEAS_TIMEOUT_MS);

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Waiting for measurement failed: %s",
                 esp_err_to_name(err));
        return err;
    }
/* Read all seven response bytes, including CRC. */
uint8_t raw[7] = {0};

err = i2c_master_receive(
    s_device,
    raw,
    sizeof(raw),
    AHT20_TIMEOUT_MS
);

if (err != ESP_OK) {
    ESP_LOGE(TAG, "Measurement data read failed: %s",
             esp_err_to_name(err));
    return err;
}

/* Log all seven bytes for CRC diagnostics. */
ESP_LOG_BUFFER_HEX_LEVEL(TAG, raw, sizeof(raw), ESP_LOG_INFO);

/* Check sensor status. */
if (raw[0] & AHT20_STATUS_BUSY) {
    ESP_LOGE(TAG, "AHT20 is still busy");
    return ESP_ERR_TIMEOUT;
}

/* Calculate CRC over the first six bytes. */
uint8_t calculated_crc = aht20_crc8(raw, 6);
uint8_t received_crc = raw[6];

if (calculated_crc == received_crc) {
    ESP_LOGI(TAG, "CRC OK: 0x%02X", received_crc);
} else {
    ESP_LOGW(TAG,
             "CRC mismatch: calculated=0x%02X received=0x%02X",
             calculated_crc,
             received_crc);
}

/* Extract 20-bit humidity value. */
uint32_t raw_humidity =
    ((uint32_t)raw[1] << 12) |
    ((uint32_t)raw[2] << 4) |
    ((uint32_t)raw[3] >> 4);

/* Extract 20-bit temperature value. */
uint32_t raw_temperature =
    (((uint32_t)raw[3] & 0x0F) << 16) |
    ((uint32_t)raw[4] << 8) |
    raw[5];

/* Convert raw values into engineering units. */
data->humidity_rh =
    ((float)raw_humidity * 100.0f) / 1048576.0f;

data->temperature_c =
    ((float)raw_temperature * 200.0f / 1048576.0f) - 50.0f;

ESP_LOGI(TAG, "Measurement successful");

return ESP_OK;

}
