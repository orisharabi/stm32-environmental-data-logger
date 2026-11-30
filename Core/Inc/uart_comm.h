/**
 * @file uart_comm.h
 * @brief Public interface for the UART communication module.
 */

#ifndef INC_UART_COMM_H_
#define INC_UART_COMM_H_

#include "sensor.h"
#include <stdint.h>

/**
 * @brief UART communication status codes.
 */
typedef enum
{
    UART_OK = 0,
    UART_INVALID_ARG,
    UART_FORMAT_ERROR,
    UART_TX_ERROR,
    UART_TX_TIMEOUT
} uart_status_t;

/**
 * @brief Formats and transmits an environmental measurement.
 * @param data Pointer to the measurement data.
 * @param sample_id Sequential measurement attempt identifier.
 * @return UART_OK on success,
 *         UART_INVALID_ARG if data is NULL,
 *         UART_FORMAT_ERROR on formatting failure or truncation,
 *         UART_TX_TIMEOUT on transmission timeout,
 *         UART_TX_ERROR on other transmission failures.
 * @pre USART2 must be initialized.
 * @note Blocking operation. Must be called outside interrupt context.
 */
uart_status_t uart_send_measurement(const sensor_data_t *data,
                                   uint32_t sample_id);

/**
 * @brief Transmits an environmental sensor error message.
 * @param status Sensor error status.
 * @return UART_OK on success,
 *         UART_INVALID_ARG if status is not a supported error,
 *         UART_TX_TIMEOUT on transmission timeout,
 *         UART_TX_ERROR on other transmission failures.
 * @pre USART2 must be initialized.
 * @note Blocking operation. Must be called outside interrupt context.
 */
uart_status_t uart_send_error(sensor_status_t status);

#endif /* INC_UART_COMM_H_ */
