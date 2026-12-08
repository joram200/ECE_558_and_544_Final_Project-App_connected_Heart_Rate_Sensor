#ifndef DS_MQTT_PARSING_H
#define DS_MQTT_PARSING_H

#include "mqtt_client.h"
#include "esp_err.h"

void onEventData_Handle(const esp_mqtt_event_handle_t event);

esp_err_t onSPINotifyPublish (void); 
uint8_t mqtt_get_bpm(void);
esp_err_t mqtt_publish_bpm (uint8_t BPM_reading);
uint8_t getAvgBPM (uint8_t newData);
#endif 