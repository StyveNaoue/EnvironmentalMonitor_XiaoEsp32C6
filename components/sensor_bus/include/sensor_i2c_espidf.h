#ifndef SENSOR_I2C_ESP_IDF_H
#define SENSOR_I2C_ESP_IDF_H

#include "driver/i2c_master.h"
#include "i2c_sensor.h"

/** @brief ESP-IDF handles associated with one attached I2C sensor device. */
typedef struct {
    i2c_master_bus_handle_t bus_handle; /**< Existing master bus used by the device. */
    i2c_master_dev_handle_t device_handle; /**< Device handle created on that bus. */
} sensor_i2c_espidf_device_t;

/**
 * @brief Attach an I2C device to an existing ESP-IDF master bus.
 * @param device State object to initialize; must not be NULL.
 * @param bus_handle Initialized ESP-IDF I2C master bus.
 * @param address 7-bit I2C device address.
 * @param scl_speed_hz I2C clock frequency for this device.
 * @return SENSOR_OK on success, otherwise an argument or I2C error.
 */
sensor_status_t sensor_i2c_espidf_attach(
    sensor_i2c_espidf_device_t *device,
    i2c_master_bus_handle_t bus_handle,
    uint8_t address,
    uint32_t scl_speed_hz);

/**
 * @brief Remove an attached device and clear its handles.
 * @param device Device state to detach; ignored if NULL or not attached.
 */
void sensor_i2c_espidf_detach(sensor_i2c_espidf_device_t *device);

/**
 * @brief Create the generic I2C callback interface for an attached device.
 * @param device Device state used as the callbacks' context.
 * @return I2C interface whose callbacks operate on device.
 */
sensor_i2c_t sensor_i2c_espidf_interface(
    sensor_i2c_espidf_device_t *device);

#endif
