
# Known Issues and Development Notes

## BMP280 intermittent readiness timeout

**Status:** Under investigation

The BMP280 occasionally returns `SENSOR_ENOTREADY` during periodic measurements.

The portable driver polls the status register (0xF3) and checks the `measuring` and `im_update` bits.

The readiness condition is:

    (status & 0x09) == 0

The current polling configuration uses:

- Timeout: 200 ms
- Polling interval: 5 ms

The application sometimes reports:

    BMP280 read failed: 8

This indicates that the sensor did not report a ready state within the configured polling period.

Subsequent measurements are successful, suggesting that the sensor continues operating after the failure.

### Investigation

The following points are being investigated:

- Actual status-register values during timeout events.
- Accuracy of the platform delay implementation.
- FreeRTOS tick resolution and minimum delay behavior.
- Timing between sensor measurements and status polling.

The issue must not be considered resolved until repeated long-duration hardware tests show reliable operation.

## Automated tests

**Status:** Pending

Host-based tests using a mock I2C interface have not yet been integrated into the working project.

## Zephyr hardware validation

**Status:** Pending

The Zephyr adapter is part of the portability architecture, but hardware validation on the nRF Connect SDK target remains outstanding.
