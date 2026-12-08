/**
 * @file    main.c
 * @brief   Application entry point: brings up Wi-Fi, OLED Display, the tasks and MQTT.
 *
 * @author  Nhat Nguyen
 */
#include "ds_wifi.h"
#include "ds_mqtt.h"
#include "esp_log.h"
#include "esp_err.h"
#include "sdkconfig.h"
#include "ds_mqtt_parsing.h"
#include "ds_max30102.h"

static const char *TAG = "main_app";

#if CONFIG_IDF_TARGET_ESP32S3
// this driver is the original testing platform:
// - refactored to use as a secondary observer that subscribe to mqtt and updates oled
// - originally used for raw testing for spi functions
#include "ds_ssd1306.h"
#include "ds_spi_p.h"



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

#elif CONFIG_IDF_TARGET_ESP32C3
// This device is an optinoal wearable sensor:
// - takes reading from max30102, process with driver.
// - ouput reading to OLED and MQTT 
// - both channels physically connected on one i2c bus

#include "ds_ssd1306.h"
#include "ds_max30102.h"
#include "ds_shared_task.h"

void app_main (void) {

    
 
    if (ssd1306_init() != ESP_OK) {
        ESP_LOGW(TAG, "no display, continuing without it");
    } 
    ESP_ERROR_CHECK(max30102_start());
    ESP_ERROR_CHECK(ds_wifi_init());
    ssd1306_print(wifi.ssid);
    mqtt = (ds_mqtt_t) {
        .handle.onEventData = onEventData_Handle // pass in new parsing
    };
    ESP_ERROR_CHECK(mqtt_app_start()); //start only after handles passed in 
    ssd1306_print_line(&mqtt.broker[7],2);
    create_tasks();

}
#elif CONFIG_IDF_TARGET_ESP32  
//builds fpga esp32 bridge, this device:
// - recieves spi messages from fpga
// - average 1-8 of the most recent valid spi values
// - outputs to MQTT

#include "ds_spi_p.h"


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

