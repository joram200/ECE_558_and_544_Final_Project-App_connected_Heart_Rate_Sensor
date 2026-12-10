/**
 * @file    main.c
 * @brief   Application entry point, one app_main() per target chip.
 *
 * The same firmware builds for three boards; exactly one app_main() is compiled,
 * selected by CONFIG_IDF_TARGET_*:
 * - ESP32-S3: observer with OLED; forwards SPI readings to MQTT.
 * - ESP32-C3: wearable; MAX30102 sensor and OLED, shows BPM received over MQTT.
 * - ESP32:    FPGA bridge; receives SPI readings and publishes them to MQTT.
 *
 * In every variant the callbacks in ::mqtt are set before mqtt_app_start(), because
 * it only installs defaults for callbacks that are still NULL.
 *
 * @author  Nhat Nguyen
 * @note    Comments by Claude (Anthropic).
 *
 * @copyright Copyright (c) 2026 Nhat Nguyen
 *            SPDX-License-Identifier: MIT (full text in workspace/LICENSE)
 */
#include "ds_wifi.h"
#include "ds_mqtt.h"
#include "esp_log.h"
#include "esp_err.h"
#include "sdkconfig.h"
#include "ds_mqtt_parsing.h"
#include "ds_max30102.h"

/** @brief Log tag (only used by the ESP32-C3 variant). */
static const char *TAG = "main_app";

/* ------------------------------------------------------------------------- */
/*  ESP32-S3 app_main                                                         */
/* ------------------------------------------------------------------------- */
#if CONFIG_IDF_TARGET_ESP32S3
// this driver is the original testing platform:
// - refactored to use as a secondary observer that subscribe to mqtt and updates oled
// - originally used for raw testing for spi functions
#include "ds_ssd1306.h"
#include "ds_spi_p.h"



/**
 * @brief  ESP32-S3 entry point: Wi-Fi, OLED, MQTT with SPI-driven publishing, then SPI.
 *
 * Note: uses the type name mqtt_globals_t, which does not exist (ds_mqtt_t); see todo.
 */
void app_main (void) {
    ESP_ERROR_CHECK(ds_wifi_init());
    ESP_ERROR_CHECK(ssd1306_init());
    mqtt = (mqtt_globals_t) {
        .notify = &SPIpdev.onSPINotify, // pushes task handle
        .onNotifyPublish = onSPINotifyPublish, // pass in new update function
        .handle.onEventData = onEventData_Handle // pass in new parsing
    };
    ESP_ERROR_CHECK(mqtt_app_start()); //start only after handles passed in
    ESP_ERROR_CHECK(spi_p_init());

}

/* ------------------------------------------------------------------------- */
/*  ESP32-C3 app_main                                                         */
/* ------------------------------------------------------------------------- */
#elif CONFIG_IDF_TARGET_ESP32C3
// This device is an optinoal wearable sensor:
// - takes reading from max30102, process with driver.
// - ouput reading to OLED and MQTT
// - both channels physically connected on one i2c bus

#include "ds_ssd1306.h"
#include "ds_max30102.h"
#include "ds_shared_task.h"

/**
 * @brief  ESP32-C3 entry point: OLED (optional), MAX30102, Wi-Fi, MQTT, then the shared
 *         BPM task. The SSID and broker host are shown on the display.
 */
void app_main (void) {



    if (ssd1306_init() != ESP_OK) {
        ESP_LOGW(TAG, "no display, continuing without it");
    }
    ESP_ERROR_CHECK(max30102_start());
    ESP_ERROR_CHECK(ds_wifi_init());
    ssd1306_print(wifi.ssid);
    mqtt = (ds_mqtt_t) {
        .handle.onConnected = c3_onConnected,   //for Monitor_mode only
        .handle.onEventData = onEventData_Handle // pass in new parsing
    };
    ESP_ERROR_CHECK(mqtt_app_start()); //start only after handles passed in
    ssd1306_print_line(&mqtt.broker[7],2);   // skip the "mqtt://" prefix
    create_tasks();

}
/* ------------------------------------------------------------------------- */
/*  ESP32 (FPGA bridge) app_main                                              */
/* ------------------------------------------------------------------------- */
#elif CONFIG_IDF_TARGET_ESP32
//builds fpga esp32 bridge, this device:
// - recieves spi messages from fpga
// - average 1-8 of the most recent valid spi values
// - outputs to MQTT

#include "ds_spi_p.h"


/**
 * @brief  ESP32 entry point: Wi-Fi, MQTT with SPI-driven publishing, then SPI.
 *
 * mqtt_app_start() runs before spi_p_init() so the notify task handle is already in
 * SPIpdev.onSPINotify when the first SPI transaction completes.
 */
void app_main (void) {
    ESP_ERROR_CHECK(ds_wifi_init());
    //this config pushes to mqtt per spi response
    mqtt = (ds_mqtt_t) {
        .notify = &SPIpdev.onSPINotify, // pushes task handle
        .onNotifyPublish = onSPINotifyPublish, // pass in new update function
        .handle.onEventData = onEventData_Handle
    };
    ESP_ERROR_CHECK(mqtt_app_start()); //start only after handles passed in
    ESP_ERROR_CHECK(spi_p_init());

}

#else
    #error "No app_main for this target"
#endif
