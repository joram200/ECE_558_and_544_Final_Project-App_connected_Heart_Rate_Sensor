/**
 * @file    ds_config.h
 * @brief   Board configuration: per-target pin/peripheral map and build-time options.
 *
 * The code author deliberately mirrored Zephyr's configuration model here, because
 * FreeRTOS/ESP-IDF has no devicetree:
 *
 * - The per-target `#if CONFIG_IDF_TARGET_*` blocks act as a DTS-like hardware
 *   description for each device/board. Each block assigns the pins and peripherals
 *   used by that board: the I2C bus (SCL/SDA), the SPI peripheral host and its
 *   CS/MOSI/MISO/CLK pins, and the SPI ready GPIO (GPIO_GPIO).
 * - The top-level task-period and timeout `#define`s act as Kconfig-like build
 *   options that tune behaviour without touching the drivers.
 *
 * Drivers include this file instead of hard-coding pins, so supporting a new board
 * means adding one more target block.
 *
 * @author  Nhat Nguyen
 * @note    Comments by Claude (Anthropic).
 *
 * @copyright Copyright (c) 2026 Nhat Nguyen
 *            SPDX-License-Identifier: MIT (full text in workspace/LICENSE)
 */

#ifndef DS_CONFIG_H
#define DS_CONFIG_H

#include "sdkconfig.h"
#include "driver/gpio.h"

/* ------------------------------------------------------------------------- */
/*  Kconfig-like build options (Zephyr: Kconfig / prj.conf)                   */
/* ------------------------------------------------------------------------- */

/** @brief Period of the SSD1306 waveform update, in ms (initial g_oled.wave.speed_ms). */
#define SSD1306_TASK_WAVE_UPDATE_MS 1000
/** @brief Period of the shared BPM update task (vTask_update_BPM), in ms. */
#define TASK_UPDATE_BMP_MS 1000

/** @brief Timeout for one mutex-protected I2C transfer, in ms. */
#define I2C_XFER_TIMEOUT_MS 100

/* ------------------------------------------------------------------------- */
/*  DTS-like hardware description per board (Zephyr: devicetree / overlay)    */
/* ------------------------------------------------------------------------- */
/*
 * One block per target chip, selected by ESP-IDF's CONFIG_IDF_TARGET_*. Every block
 * must define the same set of macros:
 *   GPIO_I2C_SCL, GPIO_I2C_SDA  I2C master bus pins (GPIO_NUM_NC if unused)
 *   SPI_PERIPHERAL_USED         SPI host used in slave mode
 *   GPIO_SPI_CS/MOSI/MISO/CLK   SPI slave pins
 *   GPIO_GPIO                   "ready" output: high while a transaction is queued
 */

#if CONFIG_IDF_TARGET_ESP32S3

    #define GPIO_I2C_SCL            GPIO_NUM_9
    #define GPIO_I2C_SDA            GPIO_NUM_10

    #define SPI_PERIPHERAL_USED     SPI3_HOST
    #define GPIO_SPI_CS             GPIO_NUM_11
    #define GPIO_SPI_MOSI           GPIO_NUM_12
    #define GPIO_SPI_MISO           GPIO_NUM_13
    #define GPIO_SPI_CLK            GPIO_NUM_14
    #define GPIO_GPIO               GPIO_NUM_15   // ready line

#elif CONFIG_IDF_TARGET_ESP32C3

    /* Wearable board: OLED and MAX30102 share this I2C bus. */
    #define GPIO_I2C_SCL  GPIO_NUM_4
    #define GPIO_I2C_SDA  GPIO_NUM_3

    #define SPI_PERIPHERAL_USED     SPI2_HOST
    #define GPIO_SPI_CS             GPIO_NUM_10
    #define GPIO_SPI_MOSI           GPIO_NUM_7
    #define GPIO_SPI_MISO           GPIO_NUM_2
    #define GPIO_SPI_CLK            GPIO_NUM_6
    #define GPIO_GPIO               GPIO_NUM_5

#elif CONFIG_IDF_TARGET_ESP32   // Pmod ESP32

    /* FPGA bridge board: no I2C devices, so the bus pins are not connected. */
    #define GPIO_I2C_SCL            GPIO_NUM_NC
    #define GPIO_I2C_SDA            GPIO_NUM_NC

    #define SPI_PERIPHERAL_USED     SPI3_HOST
    #define GPIO_SPI_CS             GPIO_NUM_5
    #define GPIO_SPI_MOSI           GPIO_NUM_23
    #define GPIO_SPI_MISO           GPIO_NUM_19
    #define GPIO_SPI_CLK            GPIO_NUM_18
    #define GPIO_GPIO               GPIO_NUM_32   // ready line

#else
    #error "Unsupported target"
#endif

#endif /* DS_CONFIG_H */
