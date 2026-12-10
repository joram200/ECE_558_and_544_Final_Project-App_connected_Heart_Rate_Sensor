/**
 * @file    ds_spi_p.c
 * @brief   SPI slave (peripheral) driver: one byte per transaction, ready-line handshake.
 *
 * A task keeps one transaction queued at a time. The driver's post-setup and
 * post-transaction callbacks drive the ready GPIO high and low, so the master only
 * clocks when the slave is listening. Each valid received byte overwrites
 * SPIpdev.rx_queue and wakes the optional SPIpdev.onSPINotify task.
 *
 * @author  Nhat Nguyen
 * @note    Comments by Claude (Anthropic).
 *
 * @copyright Copyright (c) 2026 Nhat Nguyen
 *            SPDX-License-Identifier: MIT (full text in workspace/LICENSE)
 */
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "driver/spi_slave.h"
#include "ds_spi_p.h"
#include "ds_config.h"
#include "esp_log.h"

/** @brief Priority of the SPI transaction task. */
#define TASK_SPI_PRIORITY    5
/** @brief Expected transaction length in bits (one byte). */
#define SPI_TRANS_LENGTH 8

/** @brief Log tag for this module; also used as the SPI task name. */
static const char *TAG = "SPI_PERIPHERAL";


//public
/** @brief Shared SPI peripheral instance (declared in ds_spi_p.h). */
spi_file_handle_t SPIpdev;

/* Static functions */
static void vTask_SPI(void *CallBackRef);
static esp_err_t spi_queue_transasaction (void);
static void onSetup(spi_slave_transaction_t *trans);
static void onDone(spi_slave_transaction_t *trans);

/* Public (also declared in ds_spi_p.h) */
esp_err_t spi_p_init(void);


esp_err_t spi_p_init(void){
    esp_err_t ret;
    //GPIO CONFIGS
    gpio_config_t ready_cfg = {
        .pin_bit_mask = 1ULL << GPIO_GPIO,
        .mode = GPIO_MODE_OUTPUT,
    };
    ret = gpio_config(&ready_cfg);
    if (ret != ESP_OK) {
        return ret;
    }
    /* Pull-ups keep the lines at a defined level while the master is not driving
       them, so noise is not seen as a chip select or clock edge. */
    gpio_set_pull_mode(GPIO_SPI_MOSI, GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(GPIO_SPI_CLK,  GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(GPIO_SPI_CS,   GPIO_PULLUP_ONLY);

    //SPI CONFIGS
    spi_bus_config_t buscfg = {
        .mosi_io_num = GPIO_SPI_MOSI,
        .miso_io_num = GPIO_SPI_MISO,
        .sclk_io_num = GPIO_SPI_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4096,
    };
    /* SPI mode 2 (CPOL=1, CPHA=0) must match the master. onSetup/onDone drive the
       ready line around each queued transaction. */
    spi_slave_interface_config_t slavecfg = {
        .spics_io_num = GPIO_SPI_CS,
        .queue_size = 1,
        .mode = 2,
        .post_setup_cb = onSetup,
        .post_trans_cb = onDone

    };

    ret = spi_slave_initialize(SPI_PERIPHERAL_USED, &buscfg, &slavecfg, SPI_DMA_DISABLED);
    if (ret != ESP_OK) {
        ESP_LOGE("SPI", "slave init failed: %s", esp_err_to_name(ret));
    return ret;
    }

    ESP_LOGI("SPI2", "SPI peripheral bus initialized and device attached");

    //TASK and QUEUE related itemsSPIpdev
    // Note: the task is created before the queue handles are checked (see todo).
    SPIpdev.rx_queue = xQueueCreate(1, sizeof(uint8_t));
    SPIpdev.tx_queue = xQueueCreate(10, sizeof(uint8_t));
    uint8_t err = xTaskCreate(vTask_SPI,TAG,4096, NULL, TASK_SPI_PRIORITY, NULL);

    if (SPIpdev.rx_queue == NULL || SPIpdev.tx_queue == NULL || err != pdPASS) {
    return ESP_ERR_NO_MEM;
    }

    return ret;
}

/**
 * @brief  SPI task: runs one transaction after another and notifies SPIpdev.onSPINotify
 *         after each valid one.
 *
 * @param[in] CallBackRef  Unused.
 */
static void vTask_SPI (void *CallBackRef){
    (void) CallBackRef;
    for(;;){
        esp_err_t ret = spi_queue_transasaction();  //this blocks until new transaction
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "transaction failed: %s", esp_err_to_name(ret));
        } else if (SPIpdev.onSPINotify != NULL) {
            xTaskNotifyGive(SPIpdev.onSPINotify);
        }
    }
}


/**
 * @brief  Queues one 8-bit transaction and blocks until the master has clocked it.
 *
 * Sends the next byte from SPIpdev.tx_queue (or 0) and overwrites SPIpdev.rx_queue
 * with the received byte.
 *
 * @return ESP_OK, ESP_ERR_INVALID_SIZE if the master did not clock exactly 8 bits,
 *         or the error from spi_slave_transmit().
 */
static esp_err_t spi_queue_transasaction ()
{
    uint8_t tx[4] = {0};
    uint8_t rx[4] = {0};

    uint8_t tx_value = 0;
    xQueueReceive(SPIpdev.tx_queue,&tx_value, 0);   // non-blocking: send 0 if nothing queued
    tx[0] = tx_value;

    spi_slave_transaction_t t = {
        .length = SPI_TRANS_LENGTH,        // bits, not bytes
        .tx_buffer = tx,
        .rx_buffer = rx,
    };

    //this slave_transmit blocks until the master selects us (CS) and clocks the data
    esp_err_t ret = spi_slave_transmit(SPI_PERIPHERAL_USED, &t, portMAX_DELAY);
    if (ret != ESP_OK) {
        return ret;
    }

    if (t.trans_len != SPI_TRANS_LENGTH) {
        // master didn't clock exactly 8 bits
        ESP_LOGW(TAG, "got %u bits, rx=%02X %02X",
                 (unsigned)t.trans_len, rx[0], rx[1]);
        return ESP_ERR_INVALID_SIZE;
    }

    // Overwrite: readers only care about the latest value.
    uint8_t reading = (uint8_t)rx[0] ;
    xQueueOverwrite(SPIpdev.rx_queue, &reading);

    return ESP_OK;
}

/**
 * @brief  SPI driver post-setup callback (ISR): raises the ready line.
 * @param[in] trans  Transaction just queued (unused).
 */
static void IRAM_ATTR onSetup(spi_slave_transaction_t *trans)
{
    gpio_set_level(GPIO_GPIO, 1);
}

/**
 * @brief  SPI driver post-transaction callback (ISR): lowers the ready line.
 * @param[in] trans  Transaction just completed (unused).
 */
static void IRAM_ATTR onDone(spi_slave_transaction_t *trans)
{
    gpio_set_level(GPIO_GPIO, 0);
}
