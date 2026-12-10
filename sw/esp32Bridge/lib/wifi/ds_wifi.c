/**
 * @file    ds_wifi.c
 * @brief   Wi-Fi station setup for the ESP32.
 *
 * Initialises NVS, the network stack and the Wi-Fi driver once, then tries each network
 * listed in the embedded network_config.json until an IP address is obtained.
 *
 * Expected JSON layout:
 * @code{.json}
 * { "networks": [ { "ssid": "name", "password": "secret" } ] }
 * @endcode
 *
 * @author Nhat Nguye & CLaude
 * @note    Comments by Claude (Anthropic).
 *
 * @copyright Copyright (c) 2026 Nhat Nguyen
 *            SPDX-License-Identifier: MIT (full text in workspace/LICENSE)
 */

/* ------------------------------------------------------------------------- */
/* Includes                                                                   */
/* ------------------------------------------------------------------------- */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"

#include "esp_check.h"
#include "esp_err.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include "cJSON.h"
#include "ds_wifi.h"

/* ------------------------------------------------------------------------- */
/* Macros                                                                     */
/* ------------------------------------------------------------------------- */

/** @brief Time allowed for one network to provide an IP address, in ms. */
#define CONNECT_TIMEOUT_MS  15000

/** @brief Delay before cycling through the network list again, in ms. */
#define RETRY_DELAY_MS      2000

/** @brief Event group bit set while the station has an IP address. */
#define WIFI_CONNECTED_BIT  (1 << 0)

/* ------------------------------------------------------------------------- */
/* Variables                                                                  */
/* ------------------------------------------------------------------------- */

/** @brief Start of the embedded, null-terminated network_config.json. */
extern const char network_json_start[] asm("_binary_network_config_json_start");

/** @brief Station state (declared in ds_wifi.h). */
ds_wifi_t wifi = {0}; 

/** @brief Log tag for this module. */
static const char *TAG = "wifi";

/** @brief Event group carrying ::WIFI_CONNECTED_BIT. */
static EventGroupHandle_t network_event_group;

/** @brief True once wifi_hw_init() has completed. */
static bool wifi_ready = false;

/** @brief When true, on_disconnect() reconnects to the configured network. */
static volatile bool auto_reconnect = false;

/* ------------------------------------------------------------------------- */
/* Function declarations                                                      */
/* ------------------------------------------------------------------------- */

/* Public (also declared in ds_wifi.h) */
esp_err_t ds_wifi_init(void);

/* Private */
static esp_err_t wifi_connect_from_config(void);
static esp_err_t wifi_hw_init(void);
static esp_err_t wifi_get_ip(const char *ssid, const char *password);
static void on_disconnect(void *arg, esp_event_base_t base, int32_t id, void *data);
static void event_got_ip_handler(void *arg, esp_event_base_t base, int32_t id,
                                 void *event_data);

/* ------------------------------------------------------------------------- */
/* Public functions                                                           */
/* ------------------------------------------------------------------------- */

/**
 * @brief  Initialises Wi-Fi and blocks until connected to a configured network.
 *
 * Cycles through the network list every ::RETRY_DELAY_MS until one connects.
 *
 * @note   An invalid network_config.json also keeps this looping; check the log.
 *
 * @return ESP_OK once connected, or an error if driver setup returns one.
 */
esp_err_t ds_wifi_init(void)
{
    ESP_RETURN_ON_ERROR(wifi_hw_init(), TAG, "wifi driver init stack failed");

    while (wifi_connect_from_config() != ESP_OK) {
        ESP_LOGW(TAG, "no network available, retrying");
        vTaskDelay(pdMS_TO_TICKS(RETRY_DELAY_MS));
    }
    return ESP_OK;
}

/* ------------------------------------------------------------------------- */
/* Private functions                                                          */
/* ------------------------------------------------------------------------- */

/**
 * @brief  One-time setup of NVS, the network stack and the Wi-Fi driver in station mode.
 *
 * Erases NVS if required, registers the event handlers and starts the driver. It does
 * not connect to a network. Does nothing if setup has already completed.
 *
 * @return ESP_OK on success, ESP_ERR_NO_MEM if the event group cannot be created, or the
 *         error from setting the mode or starting Wi-Fi. Other failures abort.
 */
static esp_err_t wifi_hw_init(void)
{
    if (wifi_ready) {
        return ESP_OK;
    }

    network_event_group = xEventGroupCreate();
    if (network_event_group == NULL) {
        return ESP_ERR_NO_MEM;
    }

    esp_err_t err_ret = nvs_flash_init();
    if (err_ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        err_ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err_ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err_ret);
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    if (esp_netif_create_default_wifi_sta() == NULL) {
        ESP_LOGE(TAG, "Failed to create ESP-IDF interface for Station Mode");
        abort();
    }

    wifi_init_config_t config = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&config));

    /* Register handlers before starting Wi-Fi so no event is missed */
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        IP_EVENT, IP_EVENT_STA_GOT_IP, &event_got_ip_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, &on_disconnect, NULL, NULL));

    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_STA), TAG, "set mode to STA failed");
    ESP_RETURN_ON_ERROR(esp_wifi_start(), TAG, "start WiFi hardware engine failed");
    
    /* C3 build only: cap TX power (board-specific RF/power limit; reason not recorded in the source). */
    #if CONFIG_IDF_TARGET_ESP32C3
    ESP_ERROR_CHECK(esp_wifi_set_max_tx_power(34));   /* 34 x 0.25 = 8.5 dBm */
    #endif
    
    wifi_ready = true;
    return ESP_OK;
}

/**
 * @brief  Tries each network in network_config.json, in order, until one connects.
 *
 * @pre    wifi_hw_init() has succeeded. Call ds_wifi_init() rather than this directly.
 *
 * @return ESP_OK on connection; ESP_FAIL if the JSON is invalid or has no usable entry;
 *         otherwise the error from the last wifi_get_ip() attempt.
 */
static esp_err_t wifi_connect_from_config(void)
{
    cJSON *root = cJSON_Parse(network_json_start);
    if (root == NULL) {
        ESP_LOGE(TAG, "network_config.json parse failed");
        return ESP_FAIL;
    }

    cJSON *networks = cJSON_GetObjectItem(root, "networks");
    if (!cJSON_IsArray(networks)) {
        ESP_LOGE(TAG, "network_config.json needs a networks array");
        cJSON_Delete(root);
        return ESP_FAIL;
    }

    esp_err_t err = ESP_FAIL;
    cJSON *net = NULL;
    /* The first list entry counts as the local network; any later one as remote
       (selects the MQTT broker, see ds_wifi_t::isRemote). */
    wifi.isRemote = false; 
    cJSON_ArrayForEach(net, networks) {
        cJSON *ssid = cJSON_GetObjectItem(net, "ssid");
        cJSON *pass = cJSON_GetObjectItem(net, "password");
        if (!cJSON_IsString(ssid) || !cJSON_IsString(pass)) {
            ESP_LOGW(TAG, "skipping entry without string ssid and password");
            continue;
        }

        ESP_LOGI(TAG, "trying %s", ssid->valuestring);
        err = wifi_get_ip(ssid->valuestring, pass->valuestring);
        if (err == ESP_OK) {
            break;
        }
        ESP_LOGW(TAG, "could not connect to %s", ssid->valuestring);
        wifi.isRemote = true;
    }

    cJSON_Delete(root);     /* also frees the ssid and password strings */
    return err;
}

/**
 * @brief  Connects to one access point and waits for an IP address.
 *
 * Uses a WPA2-PSK minimum threshold with both WPA3 SAE password element methods. Waits
 * up to ::CONNECT_TIMEOUT_MS, then stops retrying and disconnects.
 *
 * @pre    wifi_hw_init() has succeeded.
 *
 * @param[in] ssid      Network name.
 * @param[in] password  Network password.
 *
 * @return ESP_OK when connected, ESP_ERR_TIMEOUT if no IP address arrives in time, or
 *         the error from configuring or starting the connection.
 */
static esp_err_t wifi_get_ip(const char *ssid, const char *password)
{
    wifi_config_t wifi_config = {
        .sta = {
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
            .sae_pwe_h2e = WPA3_SAE_PWE_BOTH,
        },
    };
    strncpy((char *)wifi_config.sta.ssid, ssid, sizeof(wifi_config.sta.ssid) - 1);
    strncpy((char *)wifi_config.sta.password, password,
            sizeof(wifi_config.sta.password) - 1);

    ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_STA, &wifi_config), TAG,
                        "configure WiFi failed");
    xEventGroupClearBits(network_event_group, WIFI_CONNECTED_BIT);
    auto_reconnect = true;
    ESP_RETURN_ON_ERROR(esp_wifi_connect(), TAG, "connection failed");

    ESP_LOGI(TAG, "Waiting for Wi-Fi IP address allocation...");

    EventBits_t bits = xEventGroupWaitBits(
        network_event_group,
        WIFI_CONNECTED_BIT,
        pdFALSE,                            /* do not clear on exit */
        pdFALSE,                            /* wait for any bit */
        pdMS_TO_TICKS(CONNECT_TIMEOUT_MS));

    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI(TAG, "connected to %s", ssid);
        strncpy(wifi.ssid, ssid, sizeof(wifi.ssid) - 1);
        wifi.ssid[31] = '\0';
        return ESP_OK;
    }

    auto_reconnect = false;                 /* stop retrying this network */
    esp_wifi_disconnect();
    vTaskDelay(pdMS_TO_TICKS(500));         /* let the disconnect finish */
    return ESP_ERR_TIMEOUT;
}

/**
 * @brief  WIFI_EVENT_STA_DISCONNECTED handler.
 *
 * Clears ::WIFI_CONNECTED_BIT and reconnects if ::auto_reconnect is set.
 *
 * @param[in] arg   User argument given at registration (unused).
 * @param[in] base  Event base (unused).
 * @param[in] id    Event id (unused).
 * @param[in] data  Event data (unused).
 */
static void on_disconnect(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    xEventGroupClearBits(network_event_group, WIFI_CONNECTED_BIT);
    if (auto_reconnect) {
        esp_wifi_connect();
    }
}

/**
 * @brief  IP_EVENT_STA_GOT_IP handler.
 *
 * Stores the assigned address in ::wifi.ip, logs it and sets ::WIFI_CONNECTED_BIT.
 *
 * @param[in] arg         User argument given at registration (unused).
 * @param[in] base        Event base (unused).
 * @param[in] id          Event id (unused).
 * @param[in] event_data  Pointer to an ip_event_got_ip_t.
 */
static void event_got_ip_handler(void *arg, esp_event_base_t base, int32_t id,
                                 void *event_data)
{
    ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
    snprintf(wifi.ip, sizeof(wifi.ip), IPSTR, IP2STR(&event->ip_info.ip));
    ESP_LOGI(TAG, "Connected! IP: %s", wifi.ip);

    xEventGroupSetBits(network_event_group, WIFI_CONNECTED_BIT);
}