/**
 * @file sensor.h
 * @brief Public interface for the environmental sensor module.
 */

#ifndef INC_SENSOR_H_
#define INC_SENSOR_H_

/**
 * @brief Environmental measurement data.
 */
typedef struct
{
    float temperature_c;       /**< Temperature in degrees Celsius. */
    float humidity_percent;    /**< Relative humidity in percent. */
    float pressure_hpa;        /**< Atmospheric pressure in hPa. */
} sensor_data_t;

/**
 * @brief Sensor operation status codes.
 */
typedef enum
{
    SENSOR_OK = 0,
    SENSOR_INIT_ERROR,
    SENSOR_READ_ERROR,
    SENSOR_INVALID_ARG
} sensor_status_t;

/**
 * @brief Initializes and configures the environmental sensor.
 * @pre The I2C peripheral must be initialized.
 * @return SENSOR_OK on success, SENSOR_INIT_ERROR on failure.
 * @note Must be called outside interrupt context.
 */
sensor_status_t sensor_init(void);

/**
 * @brief Reads temperature, humidity and pressure from the sensor.
 * @param data Pointer to the destination measurement structure.
 * @return SENSOR_OK on success,
 *         SENSOR_INVALID_ARG if data is NULL,
 *         SENSOR_READ_ERROR on communication or driver failure.
 * @pre sensor_init() must have completed successfully.
 * @note Must be called outside interrupt context.
 * @note The destination structure remains unchanged on failure.
 */
sensor_status_t sensor_read(sensor_data_t *data);

#endif /* INC_SENSOR_H_ */
