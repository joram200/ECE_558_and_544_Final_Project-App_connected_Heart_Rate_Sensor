/**
 * @file    ds_i2c.c
 * @brief   Shared I2C master bus with mutex-protected transfers.
 *
 * Owns the single I2C master bus used by all I2C device drivers and wraps the
 * ESP-IDF transfer calls with a mutex so tasks can share the bus safely.
 *
 * @author  Nhat Nguyen
 * @note    Comments by Claude (Anthropic).
 *
 * @copyright Copyright (c) 2026 Nhat Nguyen
 *            SPDX-License-Identifier: MIT (full text in workspace/LICENSE)
 */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "esp_check.h"
#include "driver/i2c_master.h"
#include "ds_config.h"
#include "ds_i2c.h"


/** @brief Shared bus instance (declared in ds_i2c.h). */
ds_i2c_t i2c;

esp_err_t i2c_master_init(void)
{
    /* Every I2C driver calls this, so only the first call does the work. */
    if (i2c.isInitialized) {
        return ESP_OK;
    }
    i2c.mutex = xSemaphoreCreateMutex();
    configASSERT(i2c.mutex);

    //config the bus/master
    i2c_master_bus_config_t i2c_mst_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_NUM_0,
        .scl_io_num = GPIO_I2C_SCL,
        .sda_io_num = GPIO_I2C_SDA,
        .glitch_ignore_cnt = 7,         //glitch filter for i2c
        .flags.enable_internal_pullup = true,
    };
    //initialize master bus
    ESP_ERROR_CHECK(i2c_new_master_bus(&i2c_mst_config, &i2c.bus_handle));
    i2c.isInitialized = true;
    return ESP_OK;
}

esp_err_t i2c_mutex_transmit(i2c_master_dev_handle_t dev_handle,
                             const uint8_t *data, size_t len)
{
    xSemaphoreTake(i2c.mutex, portMAX_DELAY);
    esp_err_t ret = i2c_master_transmit(dev_handle, data, len, I2C_XFER_TIMEOUT_MS);
    xSemaphoreGive(i2c.mutex);
    return ret;
}

esp_err_t i2c_mutex_transmit_receive(i2c_master_dev_handle_t dev_handle,
                                     const uint8_t *tx, size_t tx_len,
                                     uint8_t *rx, size_t rx_len)
{
    /* One combined transfer (repeated start), so no other task can slip in
       between the register address write and the read. */
    xSemaphoreTake(i2c.mutex, portMAX_DELAY);
    esp_err_t ret = i2c_master_transmit_receive(dev_handle, tx, tx_len, rx, rx_len,
                                                I2C_XFER_TIMEOUT_MS);
    xSemaphoreGive(i2c.mutex);
    return ret;
}
