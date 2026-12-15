
#include "bmp280.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define BMP280_REG_ID          0xD0 /**< Chip identification register. */
#define BMP280_REG_RESET       0xE0 /**< Soft-reset control register. */
#define BMP280_REG_STATUS      0xF3 /**< Conversion and busy status register. */
#define BMP280_REG_CTRL_MEAS   0xF4 /**< Oversampling and operating-mode register. */
#define BMP280_REG_CONFIG      0xF5 /**< Standby, filter, and SPI configuration register. */
#define BMP280_REG_PRESS_MSB   0xF7 /**< First pressure ADC byte; temperature data follows. */
#define BMP280_REG_CALIB_START 0x88 /**< Start of the factory calibration coefficient block. */

#define BMP280_CHIP_ID         0x58 /**< Expected BMP280 identification value. */
#define BMP280_RESET_VALUE     0xB6 /**< Value written to the reset register for a soft reset. */

#define BMP280_TIMEOUT_MS      1000 /**< Timeout for BMP280 I2C register transactions. */
#define BMP280_MEAS_TIMEOUT_MS 200  /**< Maximum wait for a pressure/temperature conversion. */
#define BMP280_POLL_INTERVAL_MS 5  /**< Interval between BMP280 status-register polls. */

/** ESP-IDF log tag used for all BMP280 driver messages. */
static const char *TAG = "BMP280";

/** Factory calibration coefficients used for temperature and pressure compensation. */
typedef struct {
    uint16_t dig_T1;
    int16_t  dig_T2;
    int16_t  dig_T3;

    uint16_t dig_P1;
    int16_t  dig_P2;
    int16_t  dig_P3;
    int16_t  dig_P4;
    int16_t  dig_P5;
    int16_t  dig_P6;
    int16_t  dig_P7;
    int16_t  dig_P8;
    int16_t  dig_P9;
} bmp280_calib_t;

static i2c_master_dev_handle_t s_device = NULL;
static bmp280_calib_t s_calib;
static bool s_initialized = false;

/** @brief Reassemble two bytes into an unsigned little-endian 16-bit value. */
static uint16_t read_u16_le(const uint8_t *data)
{
    return (uint16_t)data[0] |
           ((uint16_t)data[1] << 8);
}

/** @brief Reassemble two bytes into a signed little-endian 16-bit value. */
static int16_t read_s16_le(const uint8_t *data)
{
    return (int16_t)read_u16_le(data);
}

/**
 * @brief Write one BMP280 register value.
 * @param reg Register address.
 * @param value Byte to write.
 * @return ESP-IDF I2C transaction result.
 */
static esp_err_t bmp280_write_register(uint8_t reg, uint8_t value)
{
    uint8_t tx[2] = {reg, value};

    return i2c_master_transmit(
        s_device,
        tx,
        sizeof(tx),
        BMP280_TIMEOUT_MS
    );
}

/**
 * @brief Read one byte from a BMP280 register.
 * @param reg Register address.
 * @param value Output byte.
 * @return ESP_ERR_INVALID_ARG for a null output, or the I2C transaction result.
 */
static esp_err_t bmp280_read_register(
    uint8_t reg,
    uint8_t *value)
{
    if (value == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    return i2c_master_transmit_receive(
        s_device,
        &reg,
        1,
        value,
        1,
        BMP280_TIMEOUT_MS
    );
}

/**
 * @brief Read a sequence of bytes beginning at a BMP280 register.
 * @param reg First register address.
 * @param buffer Output buffer.
 * @param length Number of bytes to read.
 * @return ESP_ERR_INVALID_ARG for invalid arguments, or the I2C transaction result.
 */
static esp_err_t bmp280_read_registers(
    uint8_t reg,
    uint8_t *buffer,
    size_t length)
{
    if (buffer == NULL || length == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    return i2c_master_transmit_receive(
        s_device,
        &reg,
        1,
        buffer,
        length,
        BMP280_TIMEOUT_MS
    );
}

/**
 * @brief Read and validate factory calibration coefficients.
 * @return ESP_OK on success, or an ESP-IDF I2C/validation error.
 */
static esp_err_t bmp280_read_calibration(void)
{
    uint8_t raw[24];

    esp_err_t err = bmp280_read_registers(
        BMP280_REG_CALIB_START,
        raw,
        sizeof(raw)
    );

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Calibration read failed: %s",
                 esp_err_to_name(err));
        return err;
    }

    s_calib.dig_T1 = read_u16_le(&raw[0]);
    s_calib.dig_T2 = read_s16_le(&raw[2]);
    s_calib.dig_T3 = read_s16_le(&raw[4]);

    s_calib.dig_P1 = read_u16_le(&raw[6]);
    s_calib.dig_P2 = read_s16_le(&raw[8]);
    s_calib.dig_P3 = read_s16_le(&raw[10]);
    s_calib.dig_P4 = read_s16_le(&raw[12]);
    s_calib.dig_P5 = read_s16_le(&raw[14]);
    s_calib.dig_P6 = read_s16_le(&raw[16]);
    s_calib.dig_P7 = read_s16_le(&raw[18]);
    s_calib.dig_P8 = read_s16_le(&raw[20]);
    s_calib.dig_P9 = read_s16_le(&raw[22]);

    // A zero P1 coefficient makes pressure compensation invalid.
    if (s_calib.dig_P1 == 0) {
        ESP_LOGE(TAG, "Invalid calibration: dig_P1 is zero");
        return ESP_ERR_INVALID_RESPONSE;
    }

    ESP_LOGI(TAG, "Factory calibration coefficients loaded");

    return ESP_OK;
}

/**
 * @brief Wait until the BMP280 is no longer converting or measuring.
 * @return ESP_OK when ready, ESP_ERR_TIMEOUT on timeout, or an I2C error.
 */
static esp_err_t bmp280_wait_for_measurement(void)
{
    TickType_t start = xTaskGetTickCount();
    TickType_t timeout = pdMS_TO_TICKS(BMP280_MEAS_TIMEOUT_MS);

    uint8_t status = 0;

    while ((xTaskGetTickCount() - start) < timeout) {

        esp_err_t err = bmp280_read_register(
            BMP280_REG_STATUS,
            &status
        );

        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Status read failed: %s",
                     esp_err_to_name(err));
            return err;
        }

        if ((status & 0x09) == 0) {
            return ESP_OK;
        }

        vTaskDelay(pdMS_TO_TICKS(5));
    }

    ESP_LOGE(TAG,
             "Measurement timeout. Status register: 0x%02X",
             status);

    return ESP_ERR_TIMEOUT;
}

/** @brief Remove the BMP280 I2C device and reset driver initialization state. */
static void bmp280_cleanup(void)
{
    if (s_device != NULL) {
        i2c_master_bus_rm_device(s_device);
        s_device = NULL;
    }

    s_initialized = false;
}

/**
 * @brief Initialize the BMP280 device and compensation configuration.
 *
 * Validates the chip ID, performs a soft reset, loads calibration coefficients,
 * and configures standby/filter/oversampling settings.
 *
 * @param bus_handle I2C master bus handle.
 * @return ESP_OK on success, ESP_ERR_INVALID_ARG for a null bus, or an ESP-IDF error.
 */
esp_err_t bmp280_init(i2c_master_bus_handle_t bus_handle)
{
    if (bus_handle == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (s_initialized) {
        return ESP_OK;
    }

    bmp280_cleanup();

    const i2c_device_config_t dev_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = BMP280_I2C_ADDRESS,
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
        bmp280_cleanup();
        return err;
    }

    uint8_t chip_id = 0;

    err = bmp280_read_register(BMP280_REG_ID, &chip_id);

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Chip ID read failed: %s",
                 esp_err_to_name(err));
        goto init_error;
    }

    ESP_LOGI(TAG, "Chip ID: 0x%02X", chip_id);

    if (chip_id != BMP280_CHIP_ID) {
        ESP_LOGE(TAG, "Unexpected chip ID. Expected 0x58");
        err = ESP_ERR_INVALID_RESPONSE;
        goto init_error;
    }

    // Soft reset.
    err = bmp280_write_register(
        BMP280_REG_RESET,
        BMP280_RESET_VALUE
    );

    if (err != ESP_OK) {
        goto init_error;
    }

    vTaskDelay(pdMS_TO_TICKS(10));

    err = bmp280_wait_for_measurement();

    if (err != ESP_OK) {
        goto init_error;
    }

    err = bmp280_read_calibration();

    if (err != ESP_OK) {
        goto init_error;
    }

    // CONFIG:
    // Standby = 500 ms (100)
    // Filter = x4 (010)
    // SPI 3-wire disabled
    err = bmp280_write_register(
        BMP280_REG_CONFIG,
        0x88
    );

    if (err != ESP_OK) {
        goto init_error;
    }

    // CTRL_MEAS:
    // Temperature oversampling = x2
    // Pressure oversampling = x16
    // Mode = normal
    err = bmp280_write_register(
        BMP280_REG_CTRL_MEAS,
        0x57
    );

    if (err != ESP_OK) {
        goto init_error;
    }

    vTaskDelay(pdMS_TO_TICKS(10));

    s_initialized = true;

    ESP_LOGI(TAG, "BMP280 initialized successfully");

    return ESP_OK;

init_error:

    ESP_LOGE(TAG, "Initialization failed: %s",
             esp_err_to_name(err));

    bmp280_cleanup();

    return err;
}

/**
 * @brief Read compensated BMP280 temperature and pressure values.
 *
 * Reads 20-bit pressure and temperature ADC values and applies the Bosch
 * compensation formulas required by the BMP280 calibration coefficients.
 *
 * @param data Output structure for the compensated values.
 * @return ESP_OK on success, or an ESP-IDF I2C/state/validation error.
 */
esp_err_t bmp280_read(bmp280_data_t *data)
{
    if (data == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (!s_initialized || s_device == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t err = bmp280_wait_for_measurement();

    if (err != ESP_OK) {
        return err;
    }

    uint8_t raw[6];

    err = bmp280_read_registers(
        BMP280_REG_PRESS_MSB,
        raw,
        sizeof(raw)
    );

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Measurement read failed: %s",
                 esp_err_to_name(err));
        return err;
    }

    // Convert 20-bit ADC values.
    int32_t adc_P =
        ((int32_t)raw[0] << 12) |
        ((int32_t)raw[1] << 4) |
        ((int32_t)raw[2] >> 4);

    int32_t adc_T =
        ((int32_t)raw[3] << 12) |
        ((int32_t)raw[4] << 4) |
        ((int32_t)raw[5] >> 4);

    // Temperature compensation.
    int32_t var1, var2;

    var1 = ((((adc_T >> 3) -
              ((int32_t)s_calib.dig_T1 << 1))) *
            (int32_t)s_calib.dig_T2) >> 11;

    var2 = (((((adc_T >> 4) -
               (int32_t)s_calib.dig_T1) *
              ((adc_T >> 4) -
               (int32_t)s_calib.dig_T1)) >> 12) *
            (int32_t)s_calib.dig_T3) >> 14;

    int32_t t_fine = var1 + var2;

    int32_t temperature_x100 =
        (t_fine * 5 + 128) >> 8;

    data->temperature_c =
        (float)temperature_x100 / 100.0f;

    /*
     * Bosch BMP280 64-bit pressure compensation.
     * Output: Q24.8 pressure in Pa.
     */
    int64_t pvar1 = (int64_t)t_fine - 128000;
    int64_t pvar2 = pvar1 * pvar1 * (int64_t)s_calib.dig_P6;

    pvar2 += pvar1 * (int64_t)s_calib.dig_P5 * 131072LL;
    pvar2 += (int64_t)s_calib.dig_P4 * 34359738368LL;

    pvar1 =
        ((pvar1 * pvar1 * (int64_t)s_calib.dig_P3) >> 8) +
        (pvar1 * (int64_t)s_calib.dig_P2 * 4096LL);

    pvar1 =
        (((1LL << 47) + pvar1) *
         (int64_t)s_calib.dig_P1) >> 33;

    if (pvar1 == 0) {
        ESP_LOGE(TAG, "Invalid pressure calibration");
        return ESP_ERR_INVALID_RESPONSE;
    }

    int64_t pressure =
        ((((int64_t)1048576 - adc_P) * (1LL << 31) - pvar2)
         * 3125LL) / pvar1;

    pvar1 =
        ((int64_t)s_calib.dig_P9 *
         ((pressure >> 13) * (pressure >> 13))) >> 25;

    pvar2 =
        ((int64_t)s_calib.dig_P8 * pressure) >> 19;

    pressure =
        ((pressure + pvar1 + pvar2) >> 8) +
        ((int64_t)s_calib.dig_P7 * 16LL);

    /* Q24.8 Pa -> hPa */
    data->pressure_hpa = (float)pressure / 25600.0f;

    return ESP_OK;
}
