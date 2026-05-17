#include "esp_log.h"
#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include "veml7700.h"

void app_main(void)
{
    // Initialize I2C bus
    i2c_master_bus_config_t bus_cfg = {
        .i2c_port = LP_I2C_NUM_0,
        .sda_io_num = 6,
        .scl_io_num = 7,
        .clk_source = LP_I2C_SCLK_DEFAULT,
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

