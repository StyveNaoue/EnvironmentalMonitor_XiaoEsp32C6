#ifndef SENSOR_ERROR_H
#define SENSOR_ERROR_H

/** @brief Common success and error results returned by sensor drivers. */
typedef enum {
    SENSOR_OK = 0,       /**< Operation completed successfully. */
    SENSOR_EINVAL,       /**< An argument or interface is invalid. */
    SENSOR_EIO,          /**< An I2C or other communication error occurred. */
    SENSOR_ETIMEOUT,     /**< The operation did not complete before timeout. */
    SENSOR_ESTATE,       /**< The driver is not in a state for this operation. */
    SENSOR_EID,          /**< The device returned an unexpected chip ID. */
    SENSOR_ECRC,         /**< Received data failed its CRC check. */
    SENSOR_ECALIBRATION, /**< Calibration data is invalid or unusable. */
    SENSOR_ENOTREADY     /**< The sensor has not completed initialization or conversion. */
} sensor_status_t;

#endif
