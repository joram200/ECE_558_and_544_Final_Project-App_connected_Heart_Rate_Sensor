#include "ds_max30102.h"
#include "ds_ssd1306.h"
#include "ds_mqtt_parsing.h"
#include "freertos/FreeRTOS.h"
#include "esp_log.h"
#include "ds_config.h"

void vTask_update_BPM (void *pvParameters);

esp_err_t create_tasks (void){
    if (xTaskCreate(vTask_update_BPM, "update BPM", 4096, NULL, 1, NULL) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

void vTask_update_BPM (void *pvParameters)
{
    (void) pvParameters;    
    TickType_t last_wake = xTaskGetTickCount();

    for (;;) {
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(TASK_UPDATE_BMP_MS));
        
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