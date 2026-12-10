/**
 * @file    ds_max30102.h
 * @brief   Minimal MAX30102 heart-rate driver for ESP-IDF (i2c_master API).
 *
 * Uses the shared I2C bus from ds_i2c.h. After max30102_start() a background task
 * reads the sensor FIFO and keeps an averaged BPM value up to date.
 *
 * For demos only, not for medical use.
 *
 * @author  Claude (Anthropic). Code written entirely by Claude.
 * @note    Comments by Claude (Anthropic).
 */
#ifndef DS_MAX30102_H
#define DS_MAX30102_H

#include <stdint.h>
#include "esp_err.h"

/**
 * @brief  Adds the sensor to the shared I2C bus, configures it and starts sampling.
 * @note   Initialises the shared I2C bus through i2c_master_init() if needed.
 * @note   Call once.
 * @return ESP_OK, ESP_ERR_NOT_FOUND on a wrong part ID, ESP_ERR_NO_MEM if the
 *         sampling task could not be created, or another error code from I2C.
 */
esp_err_t max30102_start(void);

/**
 * @brief  Latest averaged heart rate.
 * @return Beats per minute, or 0 if there is no finger or no stable reading yet.
 */
uint8_t max30102_get_bpm(void);

#endif /* DS_MAX30102_H */
