
/**
 * @file bme280_port.h
 * @brief STM32 HAL interface adapter for the Bosch BME280 driver.
 */

#ifndef INC_BME280_PORT_H_
#define INC_BME280_PORT_H_

#include "i2c.h"
#include "bme280.h"

/**
 * @brief Hardware communication context for the BME280 sensor.
 */
typedef struct
{
    I2C_HandleTypeDef *hi2c;
    uint8_t address;  /* Unshifted 7-bit I2C device address. */
} BME280_PortContext;

/**
 * @brief Reads data from BME280 registers using I2C.
 * @param reg_addr Starting register address.
 * @param reg_data Destination buffer.
 * @param len Number of bytes to read.
 * @param intf_ptr Pointer to the communication context.
 * @return 0 on success, -1 on failure.
 */
BME280_INTF_RET_TYPE BME280_Port_Read(
    uint8_t reg_addr,
    uint8_t *reg_data,
    uint32_t len,
    void *intf_ptr
);

/**
 * @brief Writes data to BME280 registers using I2C.
 * @param reg_addr Starting register address.
 * @param reg_data Source buffer.
 * @param len Number of bytes to write.
 * @param intf_ptr Pointer to the communication context.
 * @return 0 on success, -1 on failure.
 */
BME280_INTF_RET_TYPE BME280_Port_Write(
    uint8_t reg_addr,
    const uint8_t *reg_data,
    uint32_t len,
    void *intf_ptr
);

/**
 * @brief Provides a blocking delay for the Bosch driver.
 * @param period Requested delay in microseconds.
 * @param intf_ptr Unused communication context.
 * @note Delay is rounded up to milliseconds.
 * @note Must be called outside interrupt context.
 */
void BME280_Port_DelayUs(
    uint32_t period,
    void *intf_ptr
);

#endif /* INC_BME280_PORT_H_ */
