/**
 * @file    ds_shared_task.h
 * @brief   Application FreeRTOS tasks shared between targets (BPM update loop).
 *
 * @author  Nhat Nguyen
 * @note    Comments by Claude (Anthropic).
 *
 * @copyright Copyright (c) 2026 Nhat Nguyen
 *            SPDX-License-Identifier: MIT (full text in workspace/LICENSE)
 */
#ifndef DS_SHARED_TASK_H
#define DS_SHARED_TASK_H

#include "esp_err.h"

/**
 * @brief  Creates the shared application tasks (currently the BPM update task).
 *
 * Call after ssd1306_init() and mqtt_app_start(), because the task writes to the
 * display state and reads values received over MQTT.
 *
 * @return ESP_OK, or ESP_ERR_NO_MEM if a task could not be created.
 */
esp_err_t create_tasks(void);

#endif /* DS_SHARED_TASK_H */
