#include "sensor_i2c_espidf.h"
#include <stddef.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/**
 * @brief Convert an ESP-IDF error code to the shared sensor status domain.
 * @param err Result from an ESP-IDF operation.
 * @return Corresponding sensor status.
 */
static sensor_status_t map_error(esp_err_t err)
{
    if (err == ESP_OK) return SENSOR_OK;
    if (err == ESP_ERR_TIMEOUT) return SENSOR_ETIMEOUT;
    if (err == ESP_ERR_INVALID_ARG) return SENSOR_EINVAL;
    return SENSOR_EIO;
}

/** @brief ESP-IDF callback that transmits bytes to the attached device. */
static sensor_status_t esp_write(void *ctx, uint8_t address,
                                 const uint8_t *data, size_t length,
                                 uint32_t timeout_ms)
{
    (void)address;
    sensor_i2c_espidf_device_t *d = ctx;
    if (d == NULL || d->device_handle == NULL || data == NULL)
        return SENSOR_EINVAL;
    return map_error(i2c_master_transmit(d->device_handle, data, length,
                                         timeout_ms));
}

/** @brief ESP-IDF callback that receives bytes from the attached device. */
static sensor_status_t esp_read(void *ctx, uint8_t address,
                                uint8_t *data, size_t length,
                                uint32_t timeout_ms)
{
    (void)address;
    sensor_i2c_espidf_device_t *d = ctx;
    if (d == NULL || d->device_handle == NULL || data == NULL)
        return SENSOR_EINVAL;
    return map_error(i2c_master_receive(d->device_handle, data, length,
                                        timeout_ms));
}

/** @brief ESP-IDF callback that writes then reads with a repeated start. */
static sensor_status_t esp_write_read(void *ctx, uint8_t address,
                                      const uint8_t *tx, size_t tx_len,
                                      uint8_t *rx, size_t rx_len,
                                      uint32_t timeout_ms)
{
    (void)address;
    sensor_i2c_espidf_device_t *d = ctx;
    if (d == NULL || d->device_handle == NULL || tx == NULL || rx == NULL)
        return SENSOR_EINVAL;
    return map_error(i2c_master_transmit_receive(
        d->device_handle, tx, tx_len, rx, rx_len, timeout_ms));
}

/** @brief ESP-IDF callback that delays the current FreeRTOS task. */
static void esp_delay(void *ctx, uint32_t milliseconds)
{
    (void)ctx;
    TickType_t ticks = pdMS_TO_TICKS(milliseconds);

    if (milliseconds > 0 && ticks == 0) {
        ticks = 1;
    }

    vTaskDelay(ticks);
}

sensor_status_t sensor_i2c_espidf_attach(
    sensor_i2c_espidf_device_t *device,
    i2c_master_bus_handle_t bus_handle,
    uint8_t address,
    uint32_t scl_speed_hz)
{
    if (device == NULL || bus_handle == NULL || address > 0x7Fu)
        return SENSOR_EINVAL;

    device->bus_handle = bus_handle;
    device->device_handle = NULL;

    const i2c_device_config_t config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = address,
        .scl_speed_hz = scl_speed_hz
    };

    return map_error(i2c_master_bus_add_device(
        bus_handle, &config, &device->device_handle));
}

void sensor_i2c_espidf_detach(sensor_i2c_espidf_device_t *device)
{
    if (device != NULL && device->device_handle != NULL) {
        (void)i2c_master_bus_rm_device(device->device_handle);
        device->device_handle = NULL;
        device->bus_handle = NULL;
    }
}

sensor_i2c_t sensor_i2c_espidf_interface(
    sensor_i2c_espidf_device_t *device)
{
    sensor_i2c_t bus = {
        .context = device,
        .write = esp_write,
        .read = esp_read,
        .write_read = esp_write_read,
        .delay_ms = esp_delay
    };
    return bus;
}
