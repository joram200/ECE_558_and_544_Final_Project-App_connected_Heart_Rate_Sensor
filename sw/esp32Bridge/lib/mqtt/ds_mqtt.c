/**
 * @file    ds_mqtt.c
 * @brief   MQTT client for the heart-rate monitor: connection, callbacks and publishing.
 *
 * Connects to the broker named in the embedded network_config.json ("broker" or
 * "local_broker", depending on wifi.isRemote), subscribes to the command topic and
 * dispatches MQTT events through a table of replaceable callbacks (mqtt.handle). The
 * application installs its own data handler there; the default one only logs the
 * message. An optional task publishes on notification (used to forward SPI readings).
 *
 * @author Nhat Nguyen, Claude comments
 * @note    Comments by Claude (Anthropic).
 *
 * @copyright Copyright (c) 2026 Nhat Nguyen
 *            SPDX-License-Identifier: MIT (full text in workspace/LICENSE)
 */

#include "freertos/FreeRTOS.h"
#include "mqtt_client.h"
#include "esp_log.h"
#include "esp_event.h"
#include "esp_check.h"
#include <string.h>
#include <stdint.h>
#include "cJSON.h"
#include "ds_mqtt.h"
#include "ds_wifi.h"

/* ------------------------------------------------------------------------- */
/*  Global and static objects                                                */
/* ------------------------------------------------------------------------- */

/** @brief Module state (declared in ds_mqtt.h); callbacks completed by mqtt_app_start(). */
ds_mqtt_t mqtt;

/** @brief Handle of the ESP-MQTT client created by mqtt_app_start(). */
static esp_mqtt_client_handle_t s_mqtt_client = NULL;

/** @brief Start of the embedded network_config.json (added by the build, must be NUL-terminated). */
extern const char network_json_start[] asm("_binary_network_config_json_start");

/** @brief Log tag for this module. */
static const char *TAG = "MQTT_ESP";


/* ------------------------------------------------------------------------- */
/*  Prototypes (in definition order)                                         */
/* ------------------------------------------------------------------------- */

/* Default callbacks */
static void mqtt_onConnected(esp_mqtt_event_handle_t event);
static void mqtt_onDisonnected(esp_mqtt_event_handle_t event);
static void mqtt_onEventData(esp_mqtt_event_handle_t event);
static void mqtt_onError(esp_mqtt_event_handle_t event);

/* Dispatch */
static void mqtt_event_handler(void *handler_args, esp_event_base_t base,
                               int32_t event_id, void *event_data);

/* Configuration */
static esp_err_t mqtt_get_config(void);

/* optional task */
static void vTASK_publish_on_notify (void *CallBackRef);


/* ------------------------------------------------------------------------- */
/*  Public API (declared in ds_mqtt.h, same order)                           */
/* ------------------------------------------------------------------------- */

/**
 * @brief  Creates and starts the MQTT client.
 *
 * Installs the default onConnected callback if none was set (the other three defaults
 * are not installed, see the note below), loads the configuration, sets up
 * the client with a retained Last Will of "offline" on the status topic (QoS 1),
 * registers mqtt_event_handler() for all events, starts the optional notify task and
 * starts the client task. Call once Wi-Fi has an IP address.
 *
 * @return
 *   - the error from mqtt_get_config() if the configuration could not be loaded
 *   - ESP_FAIL  if the client could not be created
 *   - otherwise the result of esp_mqtt_client_start()
 *
 * @note Registration failure aborts via ESP_ERROR_CHECK.
 */
esp_err_t mqtt_app_start(void) {


    // install the default callbacks
    // Note: all four checks test onConnected, so only onConnected reliably gets its
    // default; the other three stay NULL (and are skipped) unless the app sets them.
    // Listed as a bug in docs/todo.md.
    if (mqtt.handle.onConnected == NULL)
        mqtt.handle.onConnected = mqtt_onConnected;

    if (mqtt.handle.onConnected == NULL)
        mqtt.handle.onDisconnected = mqtt_onDisonnected;

    if (mqtt.handle.onConnected == NULL)
        mqtt.handle.onEventData = mqtt_onEventData;

    if (mqtt.handle.onConnected == NULL)
        mqtt.handle.onError = mqtt_onError;

    ESP_RETURN_ON_ERROR(mqtt_get_config(), TAG, "failed to load MQTT config");

    const esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = mqtt.broker,
        .session.last_will = {
            .topic = mqtt.topic.status,
            .msg = "offline",
            .qos = 1,
            .retain = 1,
        },
    };

    s_mqtt_client = esp_mqtt_client_init(&mqtt_cfg);
    if (s_mqtt_client == NULL) {
        return ESP_FAIL;
    }

    ESP_ERROR_CHECK(esp_mqtt_client_register_event(      //sets up struct that client_start uses
        s_mqtt_client,
        ESP_EVENT_ANY_ID,
        mqtt_event_handler,
        NULL)
    );


    // The task handle is written to *mqtt.notify, which lets the producer (e.g. the
    // SPI task via SPIpdev.onSPINotify) wake this task without knowing about MQTT.
    if (mqtt.onNotifyPublish != NULL && mqtt.notify != NULL){
    xTaskCreate(
        vTASK_publish_on_notify,
        "publish_notify",
        4096,
        NULL,
        5,
        mqtt.notify);
    }
    return esp_mqtt_client_start(s_mqtt_client); //xTaskCreate lives here in this esp wrapper
}



/**
 * @brief  Publishes a message to an MQTT topic (see ds_mqtt.h for the full contract).
 *
 * @return ESP_OK, ESP_ERR_INVALID_STATE before mqtt_app_start(), ESP_ERR_INVALID_ARG,
 *         or ESP_FAIL if the client rejected the message.
 */
esp_err_t mqtt_publish(const char *topic, const char *data, int len,
                       int qos, int retain)
{
    if (s_mqtt_client == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    if (topic == NULL || (data == NULL && len > 0)) {
        return ESP_ERR_INVALID_ARG;
    }

    int msg_id = esp_mqtt_client_publish(s_mqtt_client, topic, data, len,
                                         qos, retain);
    return (msg_id < 0) ? ESP_FAIL : ESP_OK;
}


/* ------------------------------------------------------------------------- */
/*  Default callbacks                                                        */
/* ------------------------------------------------------------------------- */

/**
 * @brief  Default connect callback: subscribes to the command topic (QoS 1) and
 *         publishes a retained "online" message on the status topic (QoS 1).
 *
 * The retained "online" pairs with the retained "offline" Last Will, so subscribers
 * always see the current state.
 *
 * @param[in] event  Event delivered by the MQTT client.
 */
static void mqtt_onConnected(esp_mqtt_event_handle_t event){
    ESP_LOGI(TAG, "MQTT_EVENT_CONNECTED");
    esp_mqtt_client_subscribe(event->client, mqtt.topic.cmd, 1);
    esp_mqtt_client_publish(event->client, mqtt.topic.status, "online", 0, 1, 1);

}

/**
 * @brief  Default disconnect callback: logs a warning. The client reconnects by itself.
 *
 * @param[in] event  Event delivered by the MQTT client (unused).
 */
static void mqtt_onDisonnected(esp_mqtt_event_handle_t event){
    ESP_LOGW(TAG, "MQTT_EVENT_DISCONNECTED");
}

/**
 * @brief  Default data callback: logs the topic and payload of the received message.
 *
 * Replace this callback to handle commands. The topic and payload are not NUL-terminated,
 * so use the length fields of the event.
 *
 * @param[in] event  Event delivered by the MQTT client.
 */
static void mqtt_onEventData(esp_mqtt_event_handle_t event){
    ESP_LOGI(TAG, "TEST data: topic=%.*s payload=%.*s",
             event->topic_len, event->topic,
             event->data_len, event->data);
}

/**
 * @brief  Default error callback: logs an error.
 *
 * @param[in] event  Event delivered by the MQTT client (unused).
 */
static void mqtt_onError(esp_mqtt_event_handle_t event){
    ESP_LOGE(TAG, "MQTT_EVENT_ERROR");
}


/* ------------------------------------------------------------------------- */
/*  Dispatch                                                                 */
/* ------------------------------------------------------------------------- */

/**
 * @brief  ESP-MQTT event callback; forwards each event to the matching entry of mqtt.handle.
 *
 *   - MQTT_EVENT_CONNECTED:    calls onConnected.
 *   - MQTT_EVENT_DISCONNECTED: calls onDisconnected.
 *   - MQTT_EVENT_DATA:         calls onEventData.
 *   - MQTT_EVENT_ERROR:        calls onError.
 *
 * Entries that are NULL and all other events are ignored.
 *
 * @param[in] handler_args  User argument given at registration (unused).
 * @param[in] base          Event base (unused).
 * @param[in] event_id      One of esp_mqtt_event_id_t.
 * @param[in] event_data    Pointer to the esp_mqtt_event_t for this event.
 */
static void mqtt_event_handler(void *handler_args, esp_event_base_t base,
                               int32_t event_id, void *event_data) {

    esp_mqtt_event_handle_t event = (esp_mqtt_event_handle_t)event_data;

    switch ((esp_mqtt_event_id_t)event_id) {
        case MQTT_EVENT_CONNECTED:
            if (mqtt.handle.onConnected)
                mqtt.handle.onConnected(event);
            break;
        case MQTT_EVENT_DISCONNECTED:
            if (mqtt.handle.onDisconnected)
                mqtt.handle.onDisconnected(event);
            break;
        case MQTT_EVENT_DATA:
            if (mqtt.handle.onEventData)
                mqtt.handle.onEventData(event);
            break;
        case MQTT_EVENT_ERROR:
            if (mqtt.handle.onError)
                mqtt.handle.onError(event);
            break;
        default:
            break;
    }
}


/* ------------------------------------------------------------------------- */
/*  Configuration                                                            */
/* ------------------------------------------------------------------------- */

/**
 * @brief  Reads the broker URI and topic names from the embedded network_config.json.
 *
 * Uses "broker" when wifi.isRemote is set (connected through a fallback network) and
 * "local_broker" otherwise, plus "cmdTopic" and "statusTopic". Copies them into
 * mqtt.broker (BROKER_BUFFER_SIZE), mqtt.topic.cmd and mqtt.topic.status
 * (TOPIC_BUFFER_SIZE), truncating if needed.
 *
 * @return ESP_OK on success, ESP_FAIL if the JSON is invalid or a field is missing.
 */
static esp_err_t mqtt_get_config (void){

    cJSON *root = cJSON_Parse(network_json_start);
    if (root == NULL) {
        ESP_LOGE(TAG, "wifi_config.json parse failed");
        return ESP_FAIL;
    }


    cJSON *broker = (wifi.isRemote)? cJSON_GetObjectItem(root, "broker"):
                                     cJSON_GetObjectItem(root, "local_broker");
    cJSON *cmdTopic = cJSON_GetObjectItem(root, "cmdTopic");
    cJSON *statusTopic = cJSON_GetObjectItem(root, "statusTopic");

    esp_err_t err = ESP_FAIL;
    if (cJSON_IsString(broker) && cJSON_IsString(cmdTopic) && cJSON_IsString(statusTopic)) {
        strlcpy(mqtt.broker,broker->valuestring,BROKER_BUFFER_SIZE);
        strlcpy(mqtt.topic.cmd,cmdTopic->valuestring,TOPIC_BUFFER_SIZE);
        strlcpy(mqtt.topic.status,statusTopic->valuestring,TOPIC_BUFFER_SIZE);
        err = ESP_OK;
    } else {
        ESP_LOGE(TAG, "network_config.json needs string fields broker,cmdTopic,statusTopic");
    }

    cJSON_Delete(root);     // frees the JSON strings too, so copy them out before deleting
    return err;
}


/* ------------------------------------------------------------------------- */
/*  Optional notify-driven publish task                                       */
/* ------------------------------------------------------------------------- */

/**
 * @brief  Task that calls mqtt.onNotifyPublish() each time it is notified.
 *
 * Created by mqtt_app_start(); its handle is stored in *mqtt.notify. Publishing from
 * this task keeps network calls out of the producer (e.g. the SPI task).
 *
 * @param[in] CallBackRef  Unused.
 */
static void vTASK_publish_on_notify (void *CallBackRef){
    (void) CallBackRef;
    for(;;){
        //notifies on SPIpdev.onSPINotify
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        if (mqtt.onNotifyPublish != NULL){
        if (mqtt.onNotifyPublish() != ESP_OK) {
            ESP_LOGE(TAG,"mqtt update from spi failed");
        };
        }
    }
}
