#include "esp_err.h"
#include "hal/i2c_types.h"
#include "unity.h"
#include "unity_test_runner.h"
#include "driver/i2c_master.h"
#include <stddef.h>
#include "veml7700.h"
#include "test_mocks.h"

#define VEML7700_COMPONENT_NAME "[veml7700]"

static i2c_master_bus_handle_t s_test_bus = NULL;
static veml7700_device_t* s_test_device = NULL;

void setUp(void) {
    i2c_master_bus_config_t bus_config = {
        .i2c_port = LP_I2C_NUM_0,
        .sda_io_num = 6,
        .scl_io_num = 7,
        .clk_source = LP_I2C_SCLK_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    TEST_ASSERT_EQUAL(ESP_OK, i2c_new_master_bus(&bus_config, &s_test_bus));
    s_test_device = NULL;
}

void tearDown(void) {
    // Destroy device if it exists (to free bus)
    if (s_test_device) {
        veml7700_destroy(s_test_device);
        s_test_device = NULL;
    }
    if (s_test_bus) {
        i2c_del_master_bus(s_test_bus);
        s_test_bus = NULL;
    }

    g_calloc_will_fail = false;
    g_i2c_master_bus_add_device_will_fail = false;
    g_i2c_transmit_should_fail = false;
    g_i2c_transmit_receive_should_fail = false;
}

TEST_CASE("creating device with VALID parameters creates valid device AND destroying it frees bus", VEML7700_COMPONENT_NAME) {
    veml7700_device_t* veml7700 = NULL;
    esp_err_t err = veml7700_create(s_test_bus, &veml7700);
    TEST_ASSERT_EQUAL(ESP_OK, err);
    TEST_ASSERT_NOT_NULL(veml7700);
    s_test_device = veml7700;   // Store for cleanup

    TEST_ASSERT_EQUAL(ESP_OK, veml7700_destroy(veml7700));
    s_test_device = NULL;        // Already destroyed
}

TEST_CASE("creating device with NOT VALID pre-conditions does not create valid device", VEML7700_COMPONENT_NAME) {
    veml7700_device_t* veml7700 = NULL;

    g_calloc_will_fail = true;
    esp_err_t err = veml7700_create(s_test_bus, &veml7700);
    TEST_ASSERT_NULL(veml7700);
    TEST_ASSERT_EQUAL(ESP_ERR_NO_MEM, err);
    g_calloc_will_fail = false;

    g_i2c_master_bus_add_device_will_fail = true;
    err = veml7700_create(s_test_bus, &veml7700);
    TEST_ASSERT_NULL(veml7700);
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, err);
    g_i2c_master_bus_add_device_will_fail = false;
}

TEST_CASE("creating device with NOT VALID parameters does not create valid device", VEML7700_COMPONENT_NAME) {
    veml7700_device_t* veml7700 = NULL;
    esp_err_t err = veml7700_create(NULL, &veml7700);
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, err);
    TEST_ASSERT_NULL(veml7700);

    err = veml7700_create(s_test_bus, NULL);
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, err);
    TEST_ASSERT_NULL(veml7700);

    err = veml7700_create(NULL, NULL);
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, err);
    TEST_ASSERT_NULL(veml7700);
}

TEST_CASE("configuring invalid device returns error", VEML7700_COMPONENT_NAME) {
    veml7700_device_t* veml7700 = NULL;
    veml7700_config_t config = {0};
    esp_err_t err = veml7700_config(veml7700, config);
    TEST_ASSERT_NULL(veml7700);
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, err);
}

TEST_CASE("configuring device with NOT VALID pre conditions returns ERROR and does NOT initialize", VEML7700_COMPONENT_NAME) {
    veml7700_device_t* veml7700 = NULL;
    esp_err_t err = veml7700_create(s_test_bus, &veml7700);
    TEST_ASSERT_EQUAL(ESP_OK, err);
    TEST_ASSERT_NOT_NULL(veml7700);
    s_test_device = veml7700;

    g_i2c_transmit_should_fail = true;
    veml7700_config_t config = {0};
    err = veml7700_config(veml7700, config);
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, err);
    g_i2c_transmit_should_fail = false;

    float lux = 0.0f;
    err = veml7700_read_lux(veml7700, &lux);
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_STATE, err);
    TEST_ASSERT_EQUAL(0.0f, lux);

    // Now configure with real I2C (should succeed)
    err = veml7700_config(veml7700, config);
    TEST_ASSERT_EQUAL(ESP_OK, err);

    // Invalid argument tests
    err = veml7700_read_lux(NULL, &lux);
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, err);
    TEST_ASSERT_EQUAL(0.0f, lux);

    err = veml7700_read_lux(veml7700, NULL);
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, err);
    TEST_ASSERT_EQUAL(0.0f, lux);

    err = veml7700_read_lux(NULL, NULL);
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, err);
    TEST_ASSERT_EQUAL(0.0f, lux);

    g_i2c_transmit_receive_should_fail = true;
    err = veml7700_read_lux(veml7700, &lux);
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, err);
    TEST_ASSERT_EQUAL(0.0f, lux);
    g_i2c_transmit_receive_should_fail = false;
}

TEST_CASE("reading lux with VALID device returns VALID data", VEML7700_COMPONENT_NAME) {
    veml7700_device_t* veml7700 = NULL;
    esp_err_t err = veml7700_create(s_test_bus, &veml7700);
    TEST_ASSERT_EQUAL(ESP_OK, err);
    TEST_ASSERT_NOT_NULL(veml7700);
    s_test_device = veml7700;   // Store for cleanup

    veml7700_config_t config = {0};
    err = veml7700_config(veml7700, config);
    TEST_ASSERT_EQUAL(ESP_OK, err);

    float lux = 0.0f;
    err = veml7700_read_lux(veml7700, &lux);
    TEST_ASSERT_EQUAL(ESP_OK, err);
    TEST_ASSERT_GREATER_THAN(0.0f, lux);
}

TEST_CASE("destroying NOT VALID device leads to ERROR", VEML7700_COMPONENT_NAME) {
    esp_err_t err = veml7700_destroy(NULL);
    TEST_ASSERT_EQUAL(ESP_ERR_INVALID_ARG, err);
}
