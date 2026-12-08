/**
 * @file    ds_wifi.h
 * @brief   Public interface of the Wi-Fi station module.
 *
 * Connects the ESP32 as a station to one of the networks listed in the embedded
 * network_config.json:
 * @code{.json}
 * { "networks": [ { "ssid": "name", "password": "secret" } ] }
 * @endcode
 *
 * @author Nhat Nguyen & Claude
 */

#ifndef DS_WIFI_H
#define DS_WIFI_H

#include "esp_err.h"

/** @brief Size of ::ip_buffer: longest dotted-decimal IPv4 address plus terminator. */
#define DS_WIFI_IP_STR_LEN  16

/**
 * @brief  IPv4 address of the station as a dotted-decimal string.
 *
 * Written each time an IP address is obtained. Valid once ds_wifi_init() has returned
 * ESP_OK. It is not cleared if the connection drops. Treat as read-only.
 */
typedef struct {
/** @brief Dotted-decimal IPv4 address of the station, filled when the IP is obtained. */
    char ip[16];
/** @brief ssid name of connected wifi, filled when the IP is obtained. */
    char ssid[32];
/** @brief boolean if this wifi has internet connection, not local. */
    bool isRemote; 
}ds_wifi_t;

extern ds_wifi_t wifi;

/**
 * @brief  Initialises Wi-Fi and blocks until connected to a configured network.
 *
 * - Initialises NVS, the TCP/IP stack, the default event loop and the Wi-Fi driver
 * - Starts Wi-Fi in station mode
 * - Tries each network in network_config.json in order (WPA2-PSK minimum)
 * - Repeats the list until one provides an IP address
 *
 * If the connection later drops, the same network is retried automatically.
 *
 * @note     Call once. It creates the default event loop and station interface.
 * @warning  Does not return while no listed network is reachable, or if
 *           network_config.json is invalid.
 *
 * @return
 *  - ESP_OK once connected
 *  - ESP_ERR_NO_MEM if the event group cannot be created
 *  - Other error codes if setting the mode or starting Wi-Fi fails
 *
 * Failures in the other setup steps abort the program.
 */
esp_err_t ds_wifi_init(void);

#endif /* DS_WIFI_H */