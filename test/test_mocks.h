#ifndef TEST_MOCKS_H
#define TEST_MOCKS_H

#include "esp_err.h"

extern bool g_calloc_will_fail;
extern bool g_i2c_master_bus_add_device_will_fail;
extern bool g_i2c_transmit_should_fail;
extern bool g_i2c_transmit_receive_should_fail;

#endif // TEST_MOCKS_H
