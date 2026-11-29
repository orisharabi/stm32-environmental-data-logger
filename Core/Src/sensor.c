/**
 * @file sensor.c
 * @brief Environmental sensor module using the Bosch BME280 driver.
 */

#include "sensor.h"
#include "bme280.h"
#include "bme280_port.h"
#include <stdint.h>

#define SENSOR_I2C_ADDRESS    0x76U
#define PA_PER_HPA            100.0

static struct bme280_dev dev;
static BME280_PortContext port_ctx;

sensor_status_t sensor_init(void)
{
    /* Connect the Bosch driver to the HAL adapter. */
    dev.read = BME280_Port_Read;
    dev.write = BME280_Port_Write;
    dev.delay_us = BME280_Port_DelayUs;

    /* Configure the hardware communication context. */
    port_ctx.hi2c = &hi2c1;
    port_ctx.address = SENSOR_I2C_ADDRESS;

    dev.intf_ptr = &port_ctx;
    dev.intf = BME280_I2C_INTF;

    /* Initialize the sensor and load calibration data. */
    int8_t result = bme280_init(&dev);

    if (result != BME280_OK)
    {
        return SENSOR_INIT_ERROR;
    }

    /* Configure sensor measurement parameters. */
    struct bme280_settings settings = {0};

    settings.osr_p = BME280_OVERSAMPLING_1X;
    settings.osr_t = BME280_OVERSAMPLING_1X;
    settings.osr_h = BME280_OVERSAMPLING_1X;
    settings.filter = BME280_FILTER_COEFF_OFF;
    settings.standby_time = BME280_STANDBY_TIME_500_MS;

    result = bme280_set_sensor_settings(
        BME280_SEL_ALL_SETTINGS, &settings, &dev);

    if (result != BME280_OK)
    {
        return SENSOR_INIT_ERROR;
    }

    /* Enable continuous measurements in normal mode. */
    result = bme280_set_sensor_mode(
        BME280_POWERMODE_NORMAL, &dev);

    if (result != BME280_OK)
    {
        return SENSOR_INIT_ERROR;
    }

    return SENSOR_OK;
}

sensor_status_t sensor_read(sensor_data_t *data)
{
    if (!data)
    {
        return SENSOR_INVALID_ARG;
    }

    struct bme280_data comp_data = {0};

    /* Read compensated environmental data. */
    int8_t result = bme280_get_sensor_data(
        BME280_ALL, &comp_data, &dev);

    if (result != BME280_OK)
    {
        return SENSOR_READ_ERROR;
    }

    /* Convert Bosch data to application types and units. */
    data->temperature_c = (float)comp_data.temperature;
    data->humidity_percent = (float)comp_data.humidity;
    data->pressure_hpa = (float)(comp_data.pressure / PA_PER_HPA);

    return SENSOR_OK;
}
