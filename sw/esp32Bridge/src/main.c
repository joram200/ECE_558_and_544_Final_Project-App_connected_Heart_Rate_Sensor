/**
 * @file    main.c
 * @brief   Application entry point: brings up Wi-Fi, the LED rings, the tasks and MQTT.
 *
 * @author  Nhat Nguyen
 */
#include "ds_wifi.h"
#include "ds_mqtt.h"
#include "ds_ssd1306.h"
//#include "ds_spi.h"
#include "esp_err.h"



void app_main (void) {
    ESP_ERROR_CHECK(wifi_connect_from_config());
    ESP_ERROR_CHECK(ssd1306_init());
    ESP_ERROR_CHECK(mqtt_app_start());
    
    //ESP_ERROR_CHECK(spi_init());
    
}
