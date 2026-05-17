#ifndef VEML7700_H
#define VEML7700_H

#include "driver/i2c_types.h"
#include "esp_err.h"

/**
 * @brief Sensor gain (sensitivity) settings for the VEML7700.
 *
 * The gain can be seen as a sensitivity configuration for an ALS. Higher values are less sensitive and lower values are
 * more sensitive. Default value is 1/8.
 *
 * @note Gain settings of 1/8x or 1/4x are recommended for general indoor/outdoor use.
 *       Gains of 1x or 2x should only be used in low light (< 100 lux).
 */
typedef enum {
    VEML7700_GAIN_1 = 0, /**< 1x gain */
    VEML7700_GAIN_2 = 1, /**< 2x gain (Most sentitive, poor linearity, only works well below 100 lux) */
    VEML7700_GAIN_1_8 = 2, /**< 1/8 gain (Least sensitive, great linearity) */
    VEML7700_GAIN_1_4 = 3, /**< 1/4 gain */
} veml7700_gain_t;

/**
 * @brief Integration time (time taken to capture light) settings for the VEML7700.
 *
 * Time the ALS takes to read the light. Higher values means lower noise readings, but higher power consumption. Lower
 * values means quicker readings, and less power consumption, making it ideal for direct light. Default value is 100ms.
 */
typedef enum {
    VEML7700_INTEGRATION_TIME_100MS = 0,
    VEML7700_INTEGRATION_TIME_200MS = 1,
    VEML7700_INTEGRATION_TIME_400MS = 2,
    VEML7700_INTEGRATION_TIME_800MS = 3,
    VEML7700_INTEGRATION_TIME_25MS = 4,
    VEML7700_INTEGRATION_TIME_50MS = 5,
} veml7700_integration_time_t;

/**
 * @brief Persistence (read counts) settings for the VEML7700.
 *
 * Defines how many reading the ALS needs to make in order to output upon request. More readings means less sensitivity
 * to small changes, but more consistent readings. 1 means the sensor only reads one time to output.
 */
typedef enum {
    VEML7700_PERSISTENCE_1 = 0,
    VEML7700_PERSISTENCE_2 = 1,
    VEML7700_PERSISTENCE_4 = 2,
    VEML7700_PERSISTENCE_8 = 3,
} veml7700_persistence_t;

/**
 * @brief Interrupt settings for the VEML7700.
 *
 * If set to ON, the VEML7700 will send interruptions when the readings passes a threshold.
 *
 * @note When activated, the application developer must manually read the interrupt register for information, since it
 *       does not create an OS level interrupt.
 */
typedef enum {
    VEML7700_INTERRUPT_DISABLE = 0,
    VEML7700_INTERRUPT_ENABLE = 1,
} veml7700_interrupt_t;

/**
 * @brief Power settings for the VEML7700.
 *
 * @note the sensor can turn itself off if not read frequently (around 1 second per read) to save power.
 */
typedef enum {
    VEML7700_POWER_ON = 0,
    VEML7700_POWER_OFF = 1,
} veml7700_power_t;

/**
 * @brief VEML7700 configuration struct.
 *
 * The VEML7700 needs a configuration call with the configuration values for gain, integration time, persistence,
 * interrupt and power. This struct uses the same defaults as the VEML7700 suggests with their 0 value configuration.
 */
typedef struct {
    veml7700_gain_t gain; /**< Sensor gain setting (see @see veml7700_gain_t) */
    veml7700_integration_time_t integration_time; /**< Sensor integration time setting
                                                    (see @see veml7700_integration_time_t) */
    veml7700_persistence_t persistence; /**< Sensor persistence setting (see @see veml7700_persistence_t) */
    veml7700_interrupt_t interrupt; /**< Sensor interrupt setting (see @see veml7700_interrupt_t) */
    veml7700_power_t power; /**< Sensor power setting (see @see veml7700_power_t)  */
} veml7700_config_t;

/**
 * @brief VEML7700 device abstract device.
 *
 * Represents the VEML7700 device and is the type used in all methods of this library.
 *
 * @warning This type needs to be initialized in order to be used.
 * @see veml7700_create
 */
typedef struct veml7700_device_t veml7700_device_t;

/**
 * @brief Initialize a VEML7700 device on the I2C bus.
 *
 * This function allocates and initializes a device handle for the VEML7700 sensor.
 * The device handle must be used for all subsequent operations.
 *
 * @param[in] bus_handle I2C master bus handle (already initialized)
 * @param[out] veml7700 Pointer to device handle to be filled
 *
 * @return
 * \- ESP_OK on success
 * \- ESP_ERR_INVALID_ARG if bus_handle or veml7700 is NULL
 * \- ESP_ERR_NO_MEM if memory allocation for the device handle fails
 * \- ESP_ERR_INVALID_STATE if the I2C bus is not ready to add a device
 *
 * @warning After the device is no longer needed, you MUST call veml7700_destroy()
 *          to free resources and remove the device from the I2C bus. Failure to do so
 *          will cause memory leaks and may leave the I2C bus in an inconsistent state.
 *
 * @see veml7700_destroy
 */
esp_err_t veml7700_create(i2c_master_bus_handle_t bus_handle, veml7700_device_t** veml7700);

/**
 * @brief Configure the VEML7700 sensor with the given settings.
 *
 * This function writes the provided configuration to the sensor.
 * The configuration controls gain (sensitivity), integration time (measurement duration),
 * persistence (noise filtering), interrupt enable, and power state.
 *
 * @param[in] veml7700 Pointer to the device handle (from veml7700_create())
 * @param[in] config Configuration structure with desired settings
 *
 * @return
 * \- ESP_OK on success
 * \- ESP_ERR_INVALID_ARG if veml7700 is NULL
 * \- ESP_FAIL if I2C transmission fails (e.g., sensor not responding)
 * \- ESP_ERR_INVALID_STATE: If the device is not initialized yet
 *
 * @note The sensor requires approximately 100ms to settle after configuration.
 *
 * @warning Do not call this function while the sensor is being read in another task
 *          without proper mutual exclusion.
 *
 * @see veml7700_create
 */
esp_err_t veml7700_config(veml7700_device_t* veml7700, veml7700_config_t config);

/**
 * @brief Destroy a VEML7700 device and free its resources.
 *
 * This function removes the device from the I2C bus and deallocates the device handle.
 * After calling this, the device handle is invalid and should not be used again.
 *
 * @param[in] veml7700 Device handle to destroy
 *
 * @return
 * \- ESP_OK on success
 * \- ESP_ERR_INVALID_ARG if veml7700 is NULL
 * \- ESP_ERR_INVALID_STATE: If the device is not initialized yet
 *
 * @note This function is the counterpart to veml7700_create(). Always call it when
 *       you are finished using the sensor to avoid memory leaks.
 */
esp_err_t veml7700_destroy(veml7700_device_t* veml7700);

/**
 * @brief Read ambient light intensity and convert to lux.
 *
 * This function reads the raw ALS data from the VEML7700 sensor, applies the
 * appropriate resolution factor based on the currently configured gain and
 * integration time, and returns the computed illuminance in lux.
 *
 * @param[in] veml7700 Pointer to the device handle (from veml7700_create())
 * @param[out] lux Pointer to a float where the computed lux value will be stored
 *
 * @return  
 * \- ESP_OK: Reading was successful
 * \- ESP_ERR_INVALID_RESPONSE: I2C master transmit-receive receives NACK.  
 * \- ESP_ERR_INVALID_ARG: I2C master transmit parameter invalid.  
 * \- ESP_ERR_INVALID_STATE: If the device is not initialized yet
 * \- ESP_ERR_TIMEOUT: Operation timeout(larger than xfer_timeout_ms) because the bus is busy or hardware crash.  
 *
 * @note The function automatically blocks for the duration of the I2C transaction
 *       plus a 1ms delay to ensure sensor stability. The delay is configurable.
 *
 * @warning The resolution factor depends on the gain and integration time set by
 *          veml7700_config(). If you change the configuration, subsequent calls to
 *          this function will use the updated resolution automatically.
 *
 * @see veml7700_config
 * @see veml7700_create
 */
esp_err_t veml7700_read_lux(veml7700_device_t* veml7700, float* lux);

#endif // VEML7700_H
