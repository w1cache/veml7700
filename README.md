# VEML7700 Ambient Light Sensor Driver for ESP‑IDF

This is a pure C driver for the VEML7700 I2C ambient light sensor, built for the ESP‑IDF framework (version 6.x). It works on any ESP32 chip (ESP32, ESP32‑S, ESP32‑C, etc.) and uses the ESP‑IDF I2C master driver.

## Features

| Feature                     | Status        | Remarks                                                                 |
|-----------------------------|---------------|-------------------------------------------------------------------------|
| I2C communication           | Implemented   | Uses `i2c_master_bus` API                                               |
| Gain configuration          | Implemented   | 1, 2, 1/8, 1/4                                                          |
| Integration time selection  | Implemented   | 25, 50, 100, 200, 400, 800 ms                                           |
| Persistence setting         | Implemented   | 1, 2, 4, 8 cycles                                                       |
| Power ON/OFF                | Implemented   |                                                                         |
| Interrupt enable/disable    | **Not yet**   | Planned                                                                 |
| Lux reading                 | Implemented   | Uses internal resolution LUT                                            |
| Raw ALS reading             | **Not yet**   | Planned                                                                 |
| White channel reading       | **Not yet**   | Planned                                                                 |
| Interrupt pin handling      | **Not yet**   | Planned                                                                 |
| Thread safety               | **Not yet**   | Driver is not thread‑safe; accessing the same device from multiple tasks requires external mutexes. |
| Test coverage               | 100% branch   | Unit tests included (see `test/`), 100% branch coverage.                |

> All VEML7700 hardware features are planned for future releases.

## Dependencies

- ESP‑IDF v6.0 or later
- Component `esp_driver_i2c` (standard IDF component)

## Installation

1. Clone this repository into your project's `components/` folder:
   ```bash
   git clone https://github.com/w1cache/veml7700 components/veml7700
   ```
2. The component is automatically registered by CMake.
3. In your main component's `CMakeLists.txt`, add:
   ```cmake
   REQUIRES veml7700
   ```

## Hardware Connections

Connect the VEML7700 to your ESP board as follows:

| VEML7700 | ESP32        |
|----------|--------------|
| VCC      | 3.3V         |
| GND      | GND          |
| SCL      | I2C SCL pin  |
| SDA      | I2C SDA pin  |

**Important:** The I2C bus **must** have pull‑up resistors (typically 4.7 kΩ) on both SCL and SDA. The driver can enable internal pull‑ups via the bus configuration, but external resistors are still recommended for reliable communication.

The default I2C address is `0x10` (7‑bit).

## API Reference

The driver provides four main functions:

- `esp_err_t veml7700_create(i2c_master_bus_handle_t bus_handle, veml7700_device_t** veml7700)`
- `esp_err_t veml7700_config(veml7700_device_t* veml7700, veml7700_config_t config)`
- `esp_err_t veml7700_read_lux(veml7700_device_t* veml7700, float* lux)`
- `esp_err_t veml7700_destroy(veml7700_device_t* veml7700)`

**Configuration structure:**

```c
typedef struct {
    veml7700_gain_t gain;               // VEML7700_GAIN_1, _2, _1_8, _1_4
    veml7700_integration_time_t integration_time; // _25MS, _50MS, _100MS, _200MS, _400MS, _800MS
    veml7700_persistence_t persistence; // _1, _2, _4, _8
    veml7700_interrupt_t interrupt;     // _DISABLE (only supported now)
    veml7700_power_t power;             // VEML7700_POWER_ON / _OFF
} veml7700_config_t;
```

All parameters are packed into the sensor’s configuration register.

## Usage Example

```c
#include "esp_log.h"
#include "driver/i2c_master.h"
#include "veml7700.h"

void app_main(void)
{
    // Initialize I2C bus
    i2c_master_bus_config_t bus_cfg = {
        .i2c_port = I2C_NUM_0,              // or LP_I2C_NUM_0 for ESP32‑C6
        .sda_io_num = 6,
        .scl_io_num = 7,
        .clk_source = I2C_CLK_SRC_DEFAULT,  // or LP_I2C_SCLK_DEFAULT
        .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_cfg, &bus));

    // Create device
    veml7700_device_t* dev;
    ESP_ERROR_CHECK(veml7700_create(bus, &dev));

    // Configure sensor
    veml7700_config_t cfg = {
        .gain = VEML7700_GAIN_1,
        .integration_time = VEML7700_INTEGRATION_TIME_100MS,
        .persistence = VEML7700_PERSISTENCE_1,
        .interrupt = VEML7700_INTERRUPT_DISABLE,
        .power = VEML7700_POWER_ON,
    };
    ESP_ERROR_CHECK(veml7700_config(dev, cfg));

    // Read lux every second
    while (1) {
        float lux;
        esp_err_t err = veml7700_read_lux(dev, &lux);
        if (err == ESP_OK) {
            printf("Lux: %.2f\n", lux);
        } else {
            ESP_LOGE("APP", "Read error: %s", esp_err_to_name(err));
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }

    // Cleanup (unreachable in loop, but shown for completeness)
    veml7700_destroy(dev);
    i2c_del_master_bus(bus);
}
```

A complete, ready‑to‑run example is available in the `examples/` folder.

## Unit Tests

The driver includes a comprehensive test suite that achieves 100% line and branch coverage. The tests use linker wrapping (`--wrap`) to mock I2C functions and memory allocation, allowing full verification of error paths.

To run the tests:

```bash
cd test
idf.py build flash monitor
```

All tests should pass. The test output will confirm coverage and functionality.

## Limitations

- The driver is **not thread‑safe**. If multiple FreeRTOS tasks access the same device handle, you must protect calls with a mutex.
- Interrupt functionality is not yet implemented. The sensor’s interrupt pin cannot be used with this driver at the moment.
- The driver does not support the white channel or raw ALS readout without lux conversion.

## Roadmap (Next Steps)

- Add interrupt support (rising/falling thresholds, interrupt status register).
- Add raw ALS and white channel reading functions.
- Make driver thread‑safe (internal mutex per device).
- Support multiple sensors on the same I2C bus (already possible via separate handles).

## License

This project is licensed under the MIT License – see the [LICENSE](LICENSE) file for details.

## References

- [VEML7700 Datasheet](https://www.vishay.com/docs/84286/veml7700.pdf)
- [ESP‑IDF Programming Guide](https://docs.espressif.com/projects/esp-idf/en/latest/)
