/**
 * @file    ds_shared_task.c
 * @brief   Shared application task: feeds the current BPM to the display (and MQTT).
 *
 * @author  Nhat Nguyen
 * @note    Comments by Claude (Anthropic).
 *
 * @copyright Copyright (c) 2026 Nhat Nguyen
 *            SPDX-License-Identifier: MIT (full text in workspace/LICENSE)
 */
#include "ds_max30102.h"
#include "ds_ssd1306.h"
#include "ds_mqtt_parsing.h"
#include "freertos/FreeRTOS.h"
#include "esp_log.h"
#include "ds_config.h"
/**
 * @brief BPM source for vTask_update_BPM() (ESP32-C3 wearable).
 *        1: monitor mode (current): use the BPM received on the subscribed MQTT status
 *           topic and only update the display.
 *        0: sensor mode: read the local MAX30102 and also publish the BPM over MQTT.
 *
 * Switching between the two modes at runtime is intended but not implemented yet; today
 * the mode is fixed at compile time by this define (see docs/todo.md, DOC-001-B35).
 */
#define MONITOR_MODE 1

/* Non-static task function, but not declared in ds_shared_task.h. */
void vTask_update_BPM (void *pvParameters);

esp_err_t create_tasks (void){
    if (xTaskCreate(vTask_update_BPM, "update BPM", 4096, NULL, 1, NULL) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

/**
 * @brief  Periodic task (every TASK_UPDATE_BMP_MS): reads the BPM from the source selected
 *         by MONITOR_MODE, averages it and writes it to the OLED waveform level.
 *
 * Monitor mode (MONITOR_MODE 1, the current setting) takes the BPM from the MQTT status
 * topic and only updates the display. Sensor mode (0) reads the MAX30102 and also
 * publishes the BPM. The runtime switch between the modes is not implemented yet; the
 * branch is chosen at compile time.
 *
 * vTaskDelayUntil() keeps a fixed period regardless of how long one update takes.
 *
 * @param[in] pvParameters  Unused.
 */
void vTask_update_BPM (void *pvParameters)
{
    (void) pvParameters;    
    TickType_t last_wake = xTaskGetTickCount();

    for (;;) {
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(TASK_UPDATE_BMP_MS));

        if (MONITOR_MODE){
        uint8_t bpm = mqtt_get_bpm();
        if (bpm) {
            bpm = getAvgBPM(bpm);
            printf("bpm %u\n", bpm);
            if (bpm != 0) {
                g_oled.wave.level = bpm;
                //mqtt_publish_bpm(bpm);
            }
        }
        } else {
        uint8_t bpm = max30102_get_bpm();
        if (bpm) {
            bpm = getAvgBPM(bpm);
            printf("bpm %u\n", bpm);
            if (bpm != 0) {
                g_oled.wave.level = bpm;
                mqtt_publish_bpm(bpm);
            }
        }
        }

    }
}
