# Environmental Monitoring System

Embedded environmental monitoring project using the **Seeed Studio XIAO ESP32-C6**, BMP280 and AHT20 sensors.

### Hardware
- XIAO ESP32-C6
- BMP280 – Temperature and pressure
- AHT20 – Temperature and humidity

### Technologies
- C / C++
- ESP-IDF 5.2.6
- FreeRTOS
- I²C

### I²C Configuration

| Sensor | Address |
|---|---|
| BMP280 | `0x76` |
| AHT20 | `0x38` |

SDA: GPIO22 (D4) · SCL: GPIO23 (D5)

### Project Status
- [x] ESP32-C6 setup and I²C scanner
- [x] Sensor detection
- [ ] BMP280 and AHT20 drivers
- [ ] Sensor data acquisition
- [ ] Unit testing
- [ ] Raspberry Pi integration

### Build

```bash
idf.py set-target esp32c6
idf.py build
idf.py -p PORT flash monitor
```

See [`docs/wiring.md`](docs/wiring.md) for hardware connections and validation results.