/**
 * @file    ds_i2c.h
 * @brief   Shared I2C master bus with mutex-protected transfers.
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
    i2c_master_bus_handle_t bus_handle;
    SemaphoreHandle_t mutex;
    bool isInitialized;
} i2c_handles_t;
 
extern i2c_handles_t i2c;
 
/** @brief Creates the mutex and the I2C master bus. Call once, before any device driver. */
esp_err_t i2c_master_init(void);
 
/** @brief Mutex-protected write of @p len bytes to a device. */
esp_err_t i2c_mutex_transmit(i2c_master_dev_handle_t dev_handle,
                             const uint8_t *data, size_t len);
 
/** @brief Mutex-protected write then read, without releasing the bus in between. */
esp_err_t i2c_mutex_transmit_receive(i2c_master_dev_handle_t dev_handle,
                                     const uint8_t *tx, size_t tx_len,
                                     uint8_t *rx, size_t rx_len);
 
#endif /* DS_I2C_H */
 