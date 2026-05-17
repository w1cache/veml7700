#include "esp_err.h"
#include "driver/i2c_master.h"
#include <stddef.h>

bool g_calloc_will_fail = false;
bool g_i2c_master_bus_add_device_will_fail = false;
bool g_i2c_transmit_should_fail = false;
bool g_i2c_transmit_receive_should_fail = false;

void *__real_calloc(size_t n, size_t size);
esp_err_t __real_i2c_master_bus_add_device(i2c_master_bus_handle_t bus_handle,
                                           const i2c_device_config_t *dev_config,
                                           i2c_master_dev_handle_t *dev_handle);
esp_err_t __real_i2c_master_transmit(i2c_master_dev_handle_t i2c_dev,
                                     const uint8_t *write_buffer,
                                     size_t write_size,
                                     int xfer_timeout_ms);
esp_err_t __real_i2c_master_transmit_receive(i2c_master_dev_handle_t i2c_dev,
                                             const uint8_t *write_buffer,
                                             size_t write_size,
                                             uint8_t *read_buffer,
                                             size_t read_size,
                                             int xfer_timeout_ms);

// Wrappers
void *__wrap_calloc(size_t n, size_t size) {
    if (g_calloc_will_fail) return NULL;
    return __real_calloc(n, size);
}

esp_err_t __wrap_i2c_master_bus_add_device(i2c_master_bus_handle_t bus_handle,
                                           const i2c_device_config_t *dev_config,
                                           i2c_master_dev_handle_t *dev_handle) {
    if (g_i2c_master_bus_add_device_will_fail) return ESP_ERR_INVALID_ARG;
    return __real_i2c_master_bus_add_device(bus_handle, dev_config, dev_handle);
}

esp_err_t __wrap_i2c_master_transmit(i2c_master_dev_handle_t i2c_dev,
                                     const uint8_t *write_buffer,
                                     size_t write_size,
                                     int xfer_timeout_ms) {
    if (g_i2c_transmit_should_fail) return ESP_ERR_INVALID_ARG;
    return __real_i2c_master_transmit(i2c_dev, write_buffer, write_size, xfer_timeout_ms);
}

esp_err_t __wrap_i2c_master_transmit_receive(i2c_master_dev_handle_t i2c_dev,
                                             const uint8_t *write_buffer,
                                             size_t write_size,
                                             uint8_t *read_buffer,
                                             size_t read_size,
                                             int xfer_timeout_ms) {
    if (g_i2c_transmit_receive_should_fail) return ESP_ERR_INVALID_ARG;
    return __real_i2c_master_transmit_receive(i2c_dev, write_buffer, write_size, read_buffer, read_size, xfer_timeout_ms);
}
