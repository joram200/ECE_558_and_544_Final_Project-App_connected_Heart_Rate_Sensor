/**
 * @file  ds_spi_p.h
 * @brief SPI slave (peripheral) driver for 16-bit transactions.
 */

#ifndef DS_SPI_P_H
#define DS_SPI_P_H

#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

/**
 * @brief  Public interface to the SPI peripheral.
 */
typedef struct {
    /**
     * Latest valid value received from the master (uint16_t, length 1).
     * Created by spi_p_init(). Read with xQueuePeek() so the value stays
     * available to other readers. A peeked value is not necessarily new.
     */
    QueueHandle_t rx_queue;

    /**
     * Values to send to the master (uint16_t, length 10).
     * Created by spi_p_init(). Write with xQueueSend().
     *
     * One value, or 0 if the queue is empty, is chosen before the SPI task
     * waits for the next transaction. A newly queued value is therefore not
     * included in a transaction that is already prepared. Values are removed
     * before transfer and are not retried if the transaction fails.
     */
    QueueHandle_t tx_queue;
    /**
     * Optional task to notify after each valid 16-bit transaction, or NULL.
     * Set before calling spi_p_init() and do not change it afterward.
     * The task must remain valid while the SPI driver is running.
     */
    TaskHandle_t onSPINotify;
    
} spi_file_handle_t;

/** @brief  Shared SPI peripheral instance. */
extern spi_file_handle_t SPIpdev;

/**
 * @brief  Initializes the SPI slave and starts the SPI task.
 *
 * Configures the ready GPIO and the SPI bus, creates the RX and TX queues
 * and starts the task that handles transactions. Call once. Do not use the
 * queues until this function has returned ESP_OK. onSPIEvent may run before
 * this function returns.
 *
 * The master should wait for the ready line to go high before starting
 * each transaction.
 *
 * @note   Resources already created are not released if initialization fails.
 *
 * @return
 *   - ESP_OK          on success
 *   - ESP_ERR_NO_MEM  if a queue or the task could not be created
 *   - otherwise the error from GPIO configuration or SPI slave initialization
 */
esp_err_t spi_p_init(void);

#endif /* DS_SPI_P_H */
