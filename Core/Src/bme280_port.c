
/**
 * @file bme280_port.c
 * @brief Adapts Bosch BME280 callbacks to STM32 HAL.
 */

#include "bme280_port.h"

#define BME280_I2C_TIMEOUT_MS  100U
#define BME280_PORT_OK         0
#define BME280_PORT_ERROR     (-1)
#define I2C_7BIT_ADDRESS_MAX   0x7FU

BME280_INTF_RET_TYPE BME280_Port_Read(
    uint8_t reg_addr,
    uint8_t *reg_data,
    uint32_t len,
    void *intf_ptr)
{
    BME280_PortContext *context = intf_ptr;

    if (context == NULL ||
        context->hi2c == NULL ||
        reg_data == NULL)
    {
        return BME280_PORT_ERROR;
    }

    /* Validate the unshifted 7-bit I2C address. */
    if (context->address > I2C_7BIT_ADDRESS_MAX)
    {
        return BME280_PORT_ERROR;
    }

    /* Prevent truncation when converting to HAL's uint16_t size. */
    if (len == 0 || len > UINT16_MAX)
    {
        return BME280_PORT_ERROR;
    }

    /* STM32 HAL expects the 7-bit address shifted left by one bit. */
    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
        context->hi2c,
        context->address << 1,
        reg_addr,
        I2C_MEMADD_SIZE_8BIT,
        reg_data,
        (uint16_t)len,
        BME280_I2C_TIMEOUT_MS
    );

    return (status == HAL_OK) ? BME280_PORT_OK : BME280_PORT_ERROR;
}

BME280_INTF_RET_TYPE BME280_Port_Write(
    uint8_t reg_addr,
    const uint8_t *reg_data,
    uint32_t len,
    void *intf_ptr)
{
    BME280_PortContext *context = intf_ptr;

    if (context == NULL ||
        context->hi2c == NULL ||
        reg_data == NULL)
    {
        return BME280_PORT_ERROR;
    }

    if (context->address > I2C_7BIT_ADDRESS_MAX)
    {
        return BME280_PORT_ERROR;
    }

    if (len == 0 || len > UINT16_MAX)
    {
        return BME280_PORT_ERROR;
    }

    /* HAL's write API does not use a const-qualified buffer. */
    HAL_StatusTypeDef status = HAL_I2C_Mem_Write(
        context->hi2c,
        context->address << 1,
        reg_addr,
        I2C_MEMADD_SIZE_8BIT,
        (uint8_t *)reg_data,
        (uint16_t)len,
        BME280_I2C_TIMEOUT_MS
    );

    return (status == HAL_OK) ? BME280_PORT_OK : BME280_PORT_ERROR;
}

void BME280_Port_DelayUs(
    uint32_t period,
    void *intf_ptr)
{
    (void)intf_ptr;

    if (!period)
    {
        return;
    }

    /* Round up without risking overflow during addition. */
    uint32_t ms = period / 1000U;
    uint32_t remainder = period % 1000U;

    if (remainder)
    {
        ms++;
    }

    HAL_Delay(ms);
}
