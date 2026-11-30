#ifndef DS_MQTT_PARSING_H
#define DS_MQTT_PARSING_H


void onEventData_Handle(const esp_mqtt_event_handle_t event);

esp_err_t onSPINotifyPublish (void); 

#endif 