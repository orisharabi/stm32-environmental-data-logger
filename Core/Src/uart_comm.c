/**
 * @file uart_comm.c
 * @brief UART message formatting and transmission.
 */

#include "uart_comm.h"
#include "usart.h"
#include <stdio.h>
#include <string.h>

#define UART_TX_TIMEOUT_MS   100U
#define UART_TX_BUFFER_SIZE  128U

/**
 * @brief Transmits a prepared message and maps HAL status codes.
 * @param buffer Pointer to the message buffer.
 * @param length Number of bytes to transmit.
 * @return UART_OK, UART_TX_TIMEOUT or UART_TX_ERROR.
 * @note Blocking operation. The buffer must remain valid
 *       until transmission completes.
 */
static uart_status_t uart_transmit(const char *buffer,
                                  uint16_t length)
{
    HAL_StatusTypeDef tx_status = HAL_UART_Transmit(
        &huart2,
        (const uint8_t *)buffer,
        length,
        UART_TX_TIMEOUT_MS);

    switch (tx_status)
    {
        case HAL_OK:
            return UART_OK;

        case HAL_TIMEOUT:
            return UART_TX_TIMEOUT;

        default:
            return UART_TX_ERROR;
    }
}


uart_status_t uart_send_measurement(const sensor_data_t *data,
                                   uint32_t sample_id)
{
    if (!data)
    {
        return UART_INVALID_ARG;
    }

    char buffer[UART_TX_BUFFER_SIZE];

    int length = snprintf(buffer,
                          sizeof(buffer),
                          "DATA,%lu,%.2f,%.2f,%.2f\r\n",
                          (unsigned long)sample_id,
                          data->temperature_c,
                          data->humidity_percent,
                          data->pressure_hpa);

    if (length < 0 || length >= (int)sizeof(buffer))
    {
        return UART_FORMAT_ERROR;
    }

    return uart_transmit(buffer, (uint16_t)length);
}


uart_status_t uart_send_error(sensor_status_t status)
{
    const char *message;

    switch (status)
    {
        case SENSOR_INIT_ERROR:
            message = "ERROR,SENSOR_INIT\r\n";
            break;

        case SENSOR_READ_ERROR:
            message = "ERROR,SENSOR_READ\r\n";
            break;

        case SENSOR_INVALID_ARG:
            message = "ERROR,SENSOR_INVALID_ARG\r\n";
            break;

        default:
            return UART_INVALID_ARG;
    }

    return uart_transmit(message, (uint16_t)strlen(message));
}
