/**
 * @file    ds_i2c.h
 * @brief   Shared I2C master bus with mutex-protected transfers.
 *
 * One I2C master bus (I2C_NUM_0, pins from ds_config.h) is shared by every I2C
 * device driver (SSD1306, MAX30102). Drivers add their device to `i2c.bus_handle`
 * and use the transfer helpers below, which hold `i2c.mutex` so transfers from
 * different tasks do not interleave.
 *
 * @author  Nhat Nguyen
 * @note    Comments by Claude (Anthropic).
 *
 * @copyright Copyright (c) 2026 Nhat Nguyen
 *            SPDX-License-Identifier: MIT (full text in workspace/LICENSE)
 */
#ifndef DS_I2C_H
#define DS_I2C_H

#include <stddef.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "driver/i2c_master.h"
#include "esp_err.h"

/** @brief Handles shared by every driver on the bus. */
typedef struct {
    /** @brief Master bus handle; pass to i2c_master_bus_add_device(). */
    i2c_master_bus_handle_t bus_handle;
    /** @brief Serializes bus access; also take it around i2c_master_bus_add_device(). */
    SemaphoreHandle_t mutex;
    /** @brief True once i2c_master_init() has completed. */
    bool isInitialized;
} ds_i2c_t;

/** @brief The shared bus instance, set up by i2c_master_init(). */
extern ds_i2c_t i2c;

/**
 * @brief  Creates the mutex and the I2C master bus.
 *
 * Call before any device driver uses the bus. Later calls return ESP_OK without
 * doing anything, so each driver can call it from its own init.
 *
 * @note   Not thread-safe: call the first time from a single task.
 * @return ESP_OK. Bus creation errors abort through ESP_ERROR_CHECK.
 */
esp_err_t i2c_master_init(void);

/**
 * @brief  Mutex-protected write of @p len bytes to a device.
 *
 * @param[in] dev_handle  Device added to `i2c.bus_handle`.
 * @param[in] data        Bytes to send.
 * @param[in] len         Number of bytes.
 * @return Result of i2c_master_transmit() (timeout ::I2C_XFER_TIMEOUT_MS).
 */
esp_err_t i2c_mutex_transmit(i2c_master_dev_handle_t dev_handle,
                             const uint8_t *data, size_t len);

/**
 * @brief  Mutex-protected write then read, without releasing the bus in between.
 *
 * Typical use is a register read: write the register address, then read @p rx_len bytes.
 *
 * @param[in]  dev_handle  Device added to `i2c.bus_handle`.
 * @param[in]  tx          Bytes to write first.
 * @param[in]  tx_len      Number of bytes to write.
 * @param[out] rx          Buffer for the bytes read.
 * @param[in]  rx_len      Number of bytes to read.
 * @return Result of i2c_master_transmit_receive() (timeout ::I2C_XFER_TIMEOUT_MS).
 */
esp_err_t i2c_mutex_transmit_receive(i2c_master_dev_handle_t dev_handle,
                                     const uint8_t *tx, size_t tx_len,
                                     uint8_t *rx, size_t rx_len);

#endif /* DS_I2C_H */

