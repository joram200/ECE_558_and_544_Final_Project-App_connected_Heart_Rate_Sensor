/**
 * @file    ds_wifi.h
 * @brief   Public interface of the Wi-Fi station module.
 *
 * @author Nhat Nguyen
 */

#ifndef DS_WIFI_H
#define DS_WIFI_H
#include "esp_err.h"
/**
 * @brief Blob to Initialize, connect, and authenticate to wifi on ESP32
 *      - initialize NVS
 *      - initialize TCP/IP stack
 *      - initialize background event loop
 *      - initialize wifi hardware
 *      - configure and start wifi STA mode with espidf default configs
 *      - authenticate with WPA2_PSK
 *      - non-blocking wait to
 *
 *
 * @param[in]       ssid        string for ssid
 * @param[in]       password    string for password
 *
 * @return
 *  - aborts on error check loge
 *  - no return
 *  - on success prints out IP address granted by router DCHP to LOGI
 */

void wifi_get_ip(const char *ssid, const char *password);
/**
 * @brief  Connects to Wi-Fi using the ssid and password in the embedded network_config.json.
 *
 * Blocks until an IP address has been obtained (see wifi_get_ip()).
 *
 * @return ESP_OK on success, ESP_FAIL if the configuration is invalid.
 */
esp_err_t wifi_connect_from_config(void);

/** @brief IPv4 address of the station as a dotted-decimal string, valid after the connection is up. */
extern char ip_buffer[16];


#endif
