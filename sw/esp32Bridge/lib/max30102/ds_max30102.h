/**
 * @file    ds_max30102.h
 * @brief   Minimal MAX30102 heart-rate driver for ESP-IDF (i2c_master API).
 *
 * For demos only, not for medical use.
 */
#ifndef DS_MAX30102_H
#define DS_MAX30102_H

#include <stdint.h>
#include "esp_err.h"

/**
 * @brief  Adds the sensor to the shared I2C bus, configures it and starts sampling.
 * @note   Initialises the shared I2C bus through i2c_master_init() if needed.
 * @note   Call once.
 * @return ESP_OK, ESP_ERR_NOT_FOUND on a wrong part ID, or another error code.
 */
esp_err_t max30102_start(void);

/**
 * @brief  Latest averaged heart rate.
 * @return Beats per minute, or 0 if there is no finger or no stable reading yet.
 */
uint8_t max30102_get_bpm(void);

#endif /* DS_MAX30102_H */