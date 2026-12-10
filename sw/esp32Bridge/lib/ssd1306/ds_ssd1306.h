/**
 * @file    ds_ssd1306.h
 * @brief   SSD1306 128x64 OLED driver (I2C): text output and a scrolling BPM waveform.
 *
 * The display sits on the shared I2C bus (ds_i2c.h). ssd1306_init() starts a task that
 * either redraws the waveform periodically (g_oled.taskSel == WAVEFORM) or prints
 * g_oled.string when notified (PRINT). Text uses the 5x7 Adafruit GFX font, one
 * character per 8 pixel columns: 16 characters per line, 8 lines (pages).
 *
 * @author  Nhat Nguyen
 * @note    Comments by Claude (Anthropic).
 *
 * @copyright Copyright (c) 2026 Nhat Nguyen
 *            SPDX-License-Identifier: MIT (full text in workspace/LICENSE)
 */
#include "driver/gpio.h"

#ifndef DS_SSD1306_H
#define DS_SSD1306_H

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"


/** @brief What the display task shows. */
typedef enum {
    PRINT,      /**< Show g_oled.string; redrawn when the task is notified. */
    WAVEFORM,   /**< Scrolling waveform of g_oled.wave.level plus a clock/HR line. */
}ssd1306_taskSel_t;

/** @brief Task handles exposed by the driver. */
typedef struct {
    /** @brief Display task handle, set by ssd1306_init(). Notify it after changing taskSel or string. */
    TaskHandle_t notify;
}ssd1306_handles_t;
/** @brief Driver configuration. */
typedef struct {
    /** @brief I2C clock in Hz; 0 or outside 1 kHz..400 kHz selects 100 kHz. Set before ssd1306_init(). */
    uint32_t i2c_clock_rate;
    /** @brief Handles filled in by the driver. */
    ssd1306_handles_t handle;
}ssd1306_cfg_t;
/** @brief Waveform view settings. */
typedef struct {
    /** @brief Value plotted on the next redraw; written by other tasks, hence atomic. */
    _Atomic uint8_t level; //atomic for values shared between tasks use queue if update structs
    /** @brief Full-scale value of the waveform (level is clamped to it); set to 255 by ssd1306_init(). */
    uint8_t max;
    /** @brief Waveform redraw period in ms; set to SSD1306_TASK_WAVE_UPDATE_MS by ssd1306_init(). */
    uint32_t speed_ms;
}ssd1306_waveform_t;
/** @brief Complete display state; see ::g_oled. */
typedef struct {
    /** @brief Current view; notify cfg.handle.notify after changing it. */
    ssd1306_taskSel_t taskSel;
    /** @brief Configuration and handles. */
    ssd1306_cfg_t cfg;
    /** @brief Waveform settings; wave.level is the value plotted (the BPM in this app). */
    ssd1306_waveform_t wave;
    /** @brief NUL-terminated text shown in PRINT mode. */
    char * string;
}ssd1306_t;

/** @brief The display state shared with the application. */
extern ssd1306_t g_oled;


/**
 * @brief  Adds the display to the shared I2C bus, initialises it and starts the display task.
 *
 * Initialises the shared I2C bus if needed, sets waveform defaults (level 50, max 255,
 * period SSD1306_TASK_WAVE_UPDATE_MS, view WAVEFORM), sends the init sequence, shows a
 * start-up message and creates the display task. Call once.
 *
 * @return ESP_OK, or the I2C error if the bus, the device or the first transfers fail.
 */
esp_err_t ssd1306_init(void);

/**
 * @brief Prints string to SSD1306 display
 *      -   Adafruit GFX font[] used to convert characters of the string to pixels
 *      -   8x8 pixel per char, 16 chars per line, wraps over the 8 lines
 *
 * Clears the whole screen first. At most 128 characters are shown. Characters above
 * 127 are not supported (see todo). Aborts via ESP_ERROR_CHECK if the I2C transfer
 * fails, so only call after ssd1306_init() succeeded.
 *
 * @param[in] s       NUL-terminated string to display (NULL is ignored)
 */
void ssd1306_print(char *s);

/**
 * @brief  Prints a string on one line (page) of the display, leaving the others unchanged.
 *
 * At most 16 characters are shown. Aborts via ESP_ERROR_CHECK if the I2C transfer fails.
 *
 * @param[in] string  NUL-terminated string.
 * @param[in] page    Line number 0..7 (0 = top); other values are ignored.
 */
void ssd1306_print_line(char* string, uint8_t page);
#endif /* DS_SSD1306_H */
