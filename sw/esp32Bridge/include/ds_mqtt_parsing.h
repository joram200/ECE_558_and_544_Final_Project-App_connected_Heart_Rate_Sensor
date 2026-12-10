/**
 * @file    ds_mqtt_parsing.h
 * @brief   Application-level MQTT handlers: command/status parsing and BPM publishing.
 *
 * These functions are plugged into the callback table of the MQTT library (see
 * ds_mqtt.h, `mqtt.handle` and `mqtt.onNotifyPublish`) by app_main() in main.c, so
 * the library stays free of application logic.
 *
 * @author  Nhat Nguyen
 * @note    Comments by Claude (Anthropic).
 *
 * @copyright Copyright (c) 2026 Nhat Nguyen
 *            SPDX-License-Identifier: MIT (full text in workspace/LICENSE)
 */
#ifndef DS_MQTT_PARSING_H
#define DS_MQTT_PARSING_H

#include "mqtt_client.h"
#include "esp_err.h"

/**
 * @brief  MQTT data callback (assign to `mqtt.handle.onEventData`).
 *
 * A message on the command topic is parsed for {"run": bool}, which starts or stops
 * the measurement session. A message on the status topic is parsed for {"bpm": n},
 * which updates the value returned by mqtt_get_bpm(). Other topics are ignored.
 *
 * @param[in] event  Event delivered by the MQTT client.
 */
void onEventData_Handle(const esp_mqtt_event_handle_t event);

/**
 * @brief  Publish hook run by the MQTT notify task after each SPI transaction
 *         (assign to `mqtt.onNotifyPublish`).
 *
 * While a session is running, takes the latest SPI value, averages it with
 * getAvgBPM() and publishes {"bpm": avg} on the status topic. When the session
 * stops, the average is reset.
 *
 * @return ESP_OK (also when nothing was published), ESP_ERR_NO_MEM if the JSON
 *         object could not be created.
 */
esp_err_t onSPINotifyPublish (void);

/**
 * @brief  Last heart rate received on the status topic.
 * @return BPM value, or 0 if none has been received yet.
 */
uint8_t mqtt_get_bpm(void);

/**
 * @brief  Publishes {"bpm": BPM_reading} on the status topic while a session is running.
 *
 * When the session is stopped nothing is published and the average is reset.
 *
 * @param[in] BPM_reading  Value to publish.
 * @return ESP_OK, or ESP_ERR_NO_MEM if the JSON object could not be created.
 */
esp_err_t mqtt_publish_bpm (uint8_t BPM_reading);

/**
 * @brief  Adds a sample to the 8-entry rolling average and returns the new average.
 *
 * Until 8 samples have arrived, the average is taken over the samples seen so far.
 * Not thread-safe: the averaging state is shared by all callers.
 *
 * @param[in] newData  New BPM sample.
 * @return Rolling average in BPM.
 */
uint8_t getAvgBPM (uint8_t newData);

/**
 * @brief  Connect callback used by the ESP32-C3 build (assign to `mqtt.handle.onConnected`).
 *
 * Subscribes to the status topic so the C3 can display heart-rate values published
 * by the other boards. Unlike the library default it does not publish "online".
 *
 * @param[in] event  Event delivered by the MQTT client.
 */
void c3_onConnected(esp_mqtt_event_handle_t event);
#endif /* DS_MQTT_PARSING_H */
