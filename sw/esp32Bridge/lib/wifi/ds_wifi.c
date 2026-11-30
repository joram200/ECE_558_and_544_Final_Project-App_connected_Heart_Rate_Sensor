/**
 * @file    ds_wifi.c
 * @brief   Wi-Fi station setup for the ESP32.
 *
 * Initialises NVS, the network stack and the Wi-Fi driver, connects to the access point
 * and blocks until an IP address has been obtained.
 *
 * @author Nhat Nguyen
 */

#include <string.h>
#include "esp_err.h"
#include "esp_event.h"
#include "esp_flash.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "nvs_flash.h"
#include "cJSON.h"


/** @brief Event group bit set once the station has obtained an IP address. */
#define WIFI_CONNECTED_BIT (1 << 0)

extern const char network_json_start[] asm("_binary_network_config_json_start");

/** @brief Dotted-decimal IPv4 address string assigned to the station (filled when the IP is obtained). */
char ip_buffer[16];

//settings
// static const uint64_t connection_timeout_ms = 10000;
// static const uint32_t sleep_time_ms = 1000;

static EventGroupHandle_t network_event_group;
static const char *TAG = "wifi";

/**
 * @brief  Logs an error and aborts the program if @p esp_ret is not ESP_OK.
 *
 * @param[in] esp_ret  Result of the ESP-IDF call being checked.
 * @param[in] s        Short description of the operation, used in the log message.
 */
void err_abort(esp_err_t esp_ret, char *s){
    if (esp_ret != ESP_OK) {
        ESP_LOGE(TAG,"Error (%d): Failed to %s",esp_ret,s);
        abort();
    }
}

/**
 * @brief  IP_EVENT_STA_GOT_IP handler.
 *
 * Formats the assigned address into ip_buffer, logs it and sets WIFI_CONNECTED_BIT so
 * that wifi_get_ip() can return.
 *
 * @param[in] arg         User argument given at registration (unused).
 * @param[in] base        Event base (unused).
 * @param[in] id          Event id (unused).
 * @param[in] event_data  Pointer to an ip_event_got_ip_t.
 */
static void event_got_ip_handler(void* arg, esp_event_base_t base, int32_t id, void* event_data) {
    ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
    snprintf(ip_buffer, sizeof(ip_buffer), IPSTR, IP2STR(&event->ip_info.ip));
    ESP_LOGI("WIFI", "Connected! IP: %s", ip_buffer);

    // NATIVE BRIDGE: Use FreeRTOS to notify app_main that we are ready!
    xEventGroupSetBits(network_event_group, WIFI_CONNECTED_BIT);
}

/**
 * @brief  Brings up Wi-Fi in station mode and blocks until an IP address is assigned.
 *
 * Initialises NVS (erasing it if needed), the TCP/IP stack, the default event loop and the
 * Wi-Fi driver, registers the got-IP handler, connects to the access point (WPA2-PSK
 * threshold, WPA3 SAE H2E and hunt-and-peck both allowed) and waits on the event group.
 * Any initialisation failure aborts through err_abort().
 *
 * @param[in] ssid      Network name.
 * @param[in] password  Network password.
 */
void wifi_get_ip(const char *ssid,const char *password) {
    esp_err_t err_ret;

    network_event_group = xEventGroupCreate();

    err_ret = nvs_flash_init();
    if (err_ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        err_ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err_ret = nvs_flash_init();
    };
    err_abort(err_ret, "initialize NVS for ESP WiFi");
    err_abort(esp_netif_init(), "initialize TCP/IP stack");
    err_abort(esp_event_loop_create_default(), "initialize default background event loop");


    // Register handler Before starting wifi for interupt
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        IP_EVENT,
        IP_EVENT_STA_GOT_IP,
        &event_got_ip_handler,
        NULL,
        NULL
    ));

    wifi_init_config_t config = WIFI_INIT_CONFIG_DEFAULT();
    err_abort(esp_wifi_init(&config), "initialize WiFi with default configurations");
    esp_netif_t *sta_netif = esp_netif_create_default_wifi_sta();
    if (sta_netif == NULL) {
        ESP_LOGE(TAG, "Failed to create ESP-IDF interface for Station Mode");
        abort(); // Safely crash here since hardware initialization failed
    }
    //Wifi handshake
    wifi_config_t wifi_config = {
        .sta = {
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
            // Force standard WPA3/SAE password handling behavior
            .sae_pwe_h2e = WPA3_SAE_PWE_BOTH,
        },
    };

    strncpy((char *)wifi_config.sta.ssid, ssid, sizeof(wifi_config.sta.ssid) - 1);
    strncpy((char *)wifi_config.sta.password, password, sizeof(wifi_config.sta.password) - 1);

    err_abort(esp_wifi_set_mode(WIFI_MODE_STA), "set mode to STA");
    err_abort(esp_wifi_set_config(WIFI_IF_STA, &wifi_config),"configure WiFi");
    err_abort(esp_wifi_start(),"start WiFi hardware engine");
    err_abort(esp_wifi_connect(),"perfrom handshake and authentication with router");

    ESP_LOGI(TAG, "Waiting for Wi-Fi IP address allocation...");

    // THE GATEKEEPER: Freeze app_main right here.
    // It will consume 0% CPU until on_got_ip calls xEventGroupSetBits.
    xEventGroupWaitBits(
        network_event_group,    // The global panel
        WIFI_CONNECTED_BIT,     // The switch we are waiting for
        pdFALSE,                // Don't clear the bit automatically
        pdFALSE,                // Wait for any bit
        portMAX_DELAY           // Wait forever until it happens
    );


    //snprintf(disp.l0,5, "IP: ");
    //snprintf(disp.l0+4,16,"%s",ip_buffer);
    //disp.l7[16] = '\0';
    //dev_1306_print(disp.out);
    // 5. If we reach here, we are officially connected and have an IP!

    ESP_LOGI(TAG, "Wi-Fi Ready! Launching server...");

}

/**
 * @brief  Connects to Wi-Fi using credentials from the embedded network_config.json.
 *
 * Reads the string fields "ssid" and "password" and calls wifi_get_ip(), which blocks
 * until an IP address is obtained.
 *
 * @return ESP_OK on success, ESP_FAIL if the JSON is invalid or a field is missing.
 */
esp_err_t wifi_connect_from_config(void)
{
    cJSON *root = cJSON_Parse(network_json_start);
    if (root == NULL) {
        ESP_LOGE(TAG, "wifi_config.json parse failed");
        return ESP_FAIL;
    }

    cJSON *ssid = cJSON_GetObjectItem(root, "ssid");
    cJSON *pass = cJSON_GetObjectItem(root, "password");

    esp_err_t err = ESP_FAIL;
    if (cJSON_IsString(ssid) && cJSON_IsString(pass)) {
        wifi_get_ip(ssid->valuestring, pass->valuestring);
        err = ESP_OK;
    } else {
        ESP_LOGE(TAG, "wifi_config.json needs string fields ssid and password");
    }

    cJSON_Delete(root);     // frees the strings too, so connect before deleting
    return err;
}
