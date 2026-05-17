#include <stdlib.h>
#include "veml7700.h"
#include "esp_err.h"
#include "driver/i2c_master.h"

#define VEML7700_I2C_ADDRESS 0x10
#define VEML7700_READ_SPEED_HZ 100000

#define VEML7700_CONFIG_REG 0x00
#define VEML7700_GAIN_SHIFT 11
#define VEML7700_INTEGRATION_TIME_SHIFT 6
#define VEML7700_PERSISTENCE_SHIFT 4
#define VEML7700_INTERRUPT_SHIFT 1
#define VEML7700_POWER_SHIFT 0

#define VEML7700_READ_REG 0x04

/**
 * Resolution values for VEML7700 lux calculation
 * Integration times: 100 ms, 200 ms, 400 ms, 800 ms, 25 ms, 50 ms
 * Gains: GAIN_1, GAIN_2, GAIN_1_8, GAIN_1_4
*/

// 100 ms integration time
#define VEML7700_LUX_RESOLUTION_GAIN_1_IT_100MS 0.0672f
#define VEML7700_LUX_RESOLUTION_GAIN_2_IT_100MS 0.0336f
#define VEML7700_LUX_RESOLUTION_GAIN_1_8_IT_100MS 0.5376f
#define VEML7700_LUX_RESOLUTION_GAIN_1_4_IT_100MS 0.2688f

// 200 ms integration time
#define VEML7700_LUX_RESOLUTION_GAIN_1_IT_200MS 0.0336f
#define VEML7700_LUX_RESOLUTION_GAIN_2_IT_200MS 0.0168f
#define VEML7700_LUX_RESOLUTION_GAIN_1_8_IT_200MS 0.2688f
#define VEML7700_LUX_RESOLUTION_GAIN_1_4_IT_200MS 0.1344f

// 400 ms integration time
#define VEML7700_LUX_RESOLUTION_GAIN_1_IT_400MS 0.0168f
#define VEML7700_LUX_RESOLUTION_GAIN_2_IT_400MS 0.0084f
#define VEML7700_LUX_RESOLUTION_GAIN_1_8_IT_400MS 0.1344f
#define VEML7700_LUX_RESOLUTION_GAIN_1_4_IT_400MS 0.0672f

// 800 ms integration time
#define VEML7700_LUX_RESOLUTION_GAIN_1_IT_800MS 0.0084f
#define VEML7700_LUX_RESOLUTION_GAIN_2_IT_800MS 0.0042f
#define VEML7700_LUX_RESOLUTION_GAIN_1_8_IT_800MS 0.0672f
#define VEML7700_LUX_RESOLUTION_GAIN_1_4_IT_800MS 0.0336f

// 25 ms integration time
#define VEML7700_LUX_RESOLUTION_GAIN_1_IT_25MS 0.2688f
#define VEML7700_LUX_RESOLUTION_GAIN_2_IT_25MS 0.1344f
#define VEML7700_LUX_RESOLUTION_GAIN_1_8_IT_25MS 2.1504f
#define VEML7700_LUX_RESOLUTION_GAIN_1_4_IT_25MS 1.0752f

// 50 ms integration time
#define VEML7700_LUX_RESOLUTION_GAIN_1_IT_50MS 0.1344f
#define VEML7700_LUX_RESOLUTION_GAIN_2_IT_50MS 0.0672f
#define VEML7700_LUX_RESOLUTION_GAIN_1_8_IT_50MS 1.0752f
#define VEML7700_LUX_RESOLUTION_GAIN_1_4_IT_50MS 0.5376f

typedef struct veml7700_device_t {
    i2c_master_dev_handle_t i2c_handle;
    veml7700_config_t current_config;
    bool initialized;
} veml7700_device_t;

/**
 * In order to calculate the lux value, it is important to know the right resolution value that maps the raw bytes into
 * the correct lux value.
 *
 * Order of rows (integration time): 100, 200, 400, 800, 25, 50 ms
 * Order of columns (gain): GAIN_1, GAIN_2, GAIN_1_8, GAIN_1_4
 */
static const float resolution_lut[6][4] = {
    // 100 ms
    {VEML7700_LUX_RESOLUTION_GAIN_1_IT_100MS,
     VEML7700_LUX_RESOLUTION_GAIN_2_IT_100MS,
     VEML7700_LUX_RESOLUTION_GAIN_1_8_IT_100MS,
     VEML7700_LUX_RESOLUTION_GAIN_1_4_IT_100MS},
    // 200 ms
    {VEML7700_LUX_RESOLUTION_GAIN_1_IT_200MS,
     VEML7700_LUX_RESOLUTION_GAIN_2_IT_200MS,
     VEML7700_LUX_RESOLUTION_GAIN_1_8_IT_200MS,
     VEML7700_LUX_RESOLUTION_GAIN_1_4_IT_200MS},
    // 400 ms
    {VEML7700_LUX_RESOLUTION_GAIN_1_IT_400MS,
     VEML7700_LUX_RESOLUTION_GAIN_2_IT_400MS,
     VEML7700_LUX_RESOLUTION_GAIN_1_8_IT_400MS,
     VEML7700_LUX_RESOLUTION_GAIN_1_4_IT_400MS},
    // 800 ms
    {VEML7700_LUX_RESOLUTION_GAIN_1_IT_800MS,
     VEML7700_LUX_RESOLUTION_GAIN_2_IT_800MS,
     VEML7700_LUX_RESOLUTION_GAIN_1_8_IT_800MS,
     VEML7700_LUX_RESOLUTION_GAIN_1_4_IT_800MS},
    // 25 ms
    {VEML7700_LUX_RESOLUTION_GAIN_1_IT_25MS,
     VEML7700_LUX_RESOLUTION_GAIN_2_IT_25MS,
     VEML7700_LUX_RESOLUTION_GAIN_1_8_IT_25MS,
     VEML7700_LUX_RESOLUTION_GAIN_1_4_IT_25MS},
    // 50 ms
    {VEML7700_LUX_RESOLUTION_GAIN_1_IT_50MS,
     VEML7700_LUX_RESOLUTION_GAIN_2_IT_50MS,
     VEML7700_LUX_RESOLUTION_GAIN_1_8_IT_50MS,
     VEML7700_LUX_RESOLUTION_GAIN_1_4_IT_50MS},
};

esp_err_t veml7700_create(i2c_master_bus_handle_t bus_handle, veml7700_device_t** veml7700) {
    if (!bus_handle || !veml7700) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t ret = ESP_OK;

    veml7700_device_t* veml7700_internal = calloc(1, sizeof(**veml7700));
    if (!veml7700_internal) {
        return ESP_ERR_NO_MEM;
    }

    i2c_device_config_t veml7700_config = {
        .device_address = VEML7700_I2C_ADDRESS,
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .scl_speed_hz = VEML7700_READ_SPEED_HZ,
    };
    i2c_master_dev_handle_t veml7700_handle;
    esp_err_t err = i2c_master_bus_add_device(bus_handle, &veml7700_config, &veml7700_handle);
    if (err) {
        free(veml7700_internal);
        return err;
    }

    veml7700_internal->i2c_handle = veml7700_handle;
    veml7700_internal->initialized = false;

    *veml7700 = veml7700_internal;

    return ret;
}

esp_err_t veml7700_config(veml7700_device_t* veml7700, veml7700_config_t config) {
    if (!veml7700) {
        return ESP_ERR_INVALID_ARG;
    }    

    uint16_t raw_config = 0;
    raw_config |= (config.gain << VEML7700_GAIN_SHIFT)
        | (config.integration_time << VEML7700_INTEGRATION_TIME_SHIFT) 
        | (config.persistence << VEML7700_PERSISTENCE_SHIFT) 
        | (config.interrupt << VEML7700_INTERRUPT_SHIFT)
        | (config.power << VEML7700_POWER_SHIFT);
    
    uint8_t config_buf[3] = {
        VEML7700_CONFIG_REG,
        raw_config & 0xFF, // LSB first
        (raw_config >> 8) & 0xFF, // MSB
    };
 
    esp_err_t err = i2c_master_transmit(veml7700->i2c_handle, config_buf, sizeof(config_buf), 1000);
    if (err) {
        return err;
    }
    
    veml7700->current_config = config;
    veml7700->initialized = true;

    return ESP_OK;
}

esp_err_t veml7700_destroy(veml7700_device_t* veml7700) {
    if (!veml7700) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t ret;
    ret = i2c_master_bus_rm_device(veml7700->i2c_handle);
    free(veml7700);
    return ret;
}

esp_err_t veml7700_read_lux(veml7700_device_t* veml7700, float* lux) { 
    if (!veml7700 || !lux) {
        return ESP_ERR_INVALID_ARG;
    }
    if (!veml7700->initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t ret = ESP_OK;

    uint8_t read_lux[1] = { VEML7700_READ_REG };
    uint8_t read_buf[2];
    ret = i2c_master_transmit_receive(
            veml7700->i2c_handle,
            read_lux,
            sizeof(read_lux),
            read_buf,
            sizeof(read_buf),
            1000);
    if (ret) {
        return ret;
    }

    uint16_t raw_val = (uint16_t)(read_buf[0] | (read_buf[1] << 8));
    *lux = (float)raw_val * resolution_lut[veml7700->current_config.integration_time][veml7700->current_config.gain];

    return ret;
}
