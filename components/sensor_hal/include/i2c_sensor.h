#ifndef I2C_SENSOR_H
#define I2C_SENSOR_H

#include <stddef.h>
#include <stdint.h>
#include "sensor_error.h"

/**
 * @brief Platform-independent I2C operations used by sensor drivers.
 *
 * Each callback returns SENSOR_OK or a sensor_status_t error. The write_read
 * callback must perform a write followed by a repeated-start read, without
 * inserting a STOP between the two phases. timeout_ms is the maximum time the
 * platform adapter should wait for a transaction.
 */
typedef struct {
    void *context; /**< Platform-specific state passed to every callback. */

    /** Write bytes to a 7-bit I2C device address. */
    sensor_status_t (*write)(
        void *context, uint8_t address,
        const uint8_t *data, size_t length, uint32_t timeout_ms);

    /** Read bytes from a 7-bit I2C device address. */
    sensor_status_t (*read)(
        void *context, uint8_t address,
        uint8_t *data, size_t length, uint32_t timeout_ms);

    /** Write register/address bytes, then read bytes using a repeated start. */
    sensor_status_t (*write_read)(
        void *context, uint8_t address,
        const uint8_t *tx_data, size_t tx_length,
        uint8_t *rx_data, size_t rx_length, uint32_t timeout_ms);

    /** Delay for the requested duration using the platform's timing facility. */
    void (*delay_ms)(void *context, uint32_t milliseconds);
} sensor_i2c_t;

/**
 * @brief Check whether an I2C interface supplies all required callbacks.
 * @param bus Interface to validate; may be NULL.
 * @return Nonzero if the interface and all callbacks are valid, otherwise 0.
 */
static inline int sensor_i2c_is_valid(const sensor_i2c_t *bus)
{
    return bus != NULL &&
           bus->write != NULL &&
           bus->read != NULL &&
           bus->write_read != NULL &&
           bus->delay_ms != NULL;
}

#endif
