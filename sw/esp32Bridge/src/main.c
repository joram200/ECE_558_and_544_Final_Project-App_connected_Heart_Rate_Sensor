/**
 * @file    main.c
 * @brief   Application entry point: brings up Wi-Fi, OLED Display, the tasks and MQTT.
 *
 * @author  Nhat Nguyen
 */
#include "ds_wifi.h"
#include "ds_mqtt.h"
#include "ds_ssd1306.h"
//#include "ds_spi.h"
#include "esp_err.h"
#include "ds_spi_p.h"
#include "ds_mqtt_parsing.h"


void app_main (void) {
    ESP_ERROR_CHECK(wifi_connect_from_config());
    ESP_ERROR_CHECK(ssd1306_init());
    mqtt = (mqtt_globals_t) {
        .notify = &SPIpdev.onSPINotify, // pushes task handle
        .onNotifyPublish = onSPINotifyPublish, // pass in new update function
        .handle.onEventData = onEventData_Handle // pass in new parsing
    };
    ESP_ERROR_CHECK(mqtt_app_start()); //start only after handles passed in 
    ESP_ERROR_CHECK(spi_p_init());

}



