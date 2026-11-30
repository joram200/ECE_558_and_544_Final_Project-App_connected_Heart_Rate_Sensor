/**
 * @file    ds_mqtt.c
 * @brief   MQTT command/status interface for the LED fixture controller.
 *
 * Connects to the broker named in the embedded network_config.json, subscribes to the
 * command topic and dispatches MQTT events through a table of replaceable callbacks
 * (mqtt.handle). The data callback is the hook where incoming commands are handled;
 * the default one only logs the message.
 *
 * @author Nhat Nguyen, Claude comments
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


/* ------------------------------------------------------------------------- */
/*  Definitions                                                              */
/* ------------------------------------------------------------------------- */

/** @brief Size of the broker URI and topic name buffers, in bytes (including the terminator). */
#define TOPIC_BUFFER_SIZE 64u

/* ------------------------------------------------------------------------- */
/*  Global and static objects                                                */
/* ------------------------------------------------------------------------- */

/** @brief Active callback table; filled with the defaults by mqtt_app_start(). and notify/callback options */
mqtt_globals_t mqtt;

/** @brief Handle of the ESP-MQTT client created by mqtt_app_start(). */
static esp_mqtt_client_handle_t s_mqtt_client = NULL;

/** @brief Start of the embedded network_config.json (added by the build, must be NUL-terminated). */
extern const char network_json_start[] asm("_binary_network_config_json_start");

/** @brief Log tag for this module. */
static const char *TAG = "MQTT_ESP";
/** @brief Broker URI, loaded from network_config.json ("broker"). */
static char BROKER_URI [TOPIC_BUFFER_SIZE];
/** @brief Topic the device receives commands on ("cmdTopic"). */
char TOPIC_CMD [TOPIC_BUFFER_SIZE];
/** @brief Topic the device publishes replies, reports and availability on ("statusTopic"). */
char TOPIC_STATUS [TOPIC_BUFFER_SIZE];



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

/* Public API (declared in ds_mqtt.h): mqtt_app_start() */


/* ------------------------------------------------------------------------- */
/*  Default callbacks                                                        */
/* ------------------------------------------------------------------------- */

/**
 * @brief  Default connect callback: subscribes to the command topic (QoS 1) and
 *         publishes a retained "online" message on the status topic (QoS 1).
 *
 * @param[in] event  Event delivered by the MQTT client.
 */
static void mqtt_onConnected(esp_mqtt_event_handle_t event){
    ESP_LOGI(TAG, "MQTT_EVENT_CONNECTED");
    esp_mqtt_client_subscribe(event->client, TOPIC_CMD, 1);
    esp_mqtt_client_publish(event->client, TOPIC_STATUS, "online", 0, 1, 1);
}

/**
 * @brief  Default disconnect callback: logs a warning.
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
 * Expects string fields "broker", "cmdTopic" and "statusTopic" and copies them into
 * BROKER_URI, TOPIC_CMD and TOPIC_STATUS (truncated to TOPIC_BUFFER_SIZE).
 *
 * @return ESP_OK on success, ESP_FAIL if the JSON is invalid or a field is missing.
 */
static esp_err_t mqtt_get_config (void){

    cJSON *root = cJSON_Parse(network_json_start);
    if (root == NULL) {
        ESP_LOGE(TAG, "wifi_config.json parse failed");
        return ESP_FAIL;
    }

    cJSON *broker = cJSON_GetObjectItem(root, "broker");
    cJSON *cmdTopic = cJSON_GetObjectItem(root, "cmdTopic");
    cJSON *statusTopic = cJSON_GetObjectItem(root, "statusTopic");

    esp_err_t err = ESP_FAIL;
    if (cJSON_IsString(broker) && cJSON_IsString(cmdTopic) && cJSON_IsString(statusTopic)) {
        strlcpy(BROKER_URI,broker->valuestring,TOPIC_BUFFER_SIZE);
        strlcpy(TOPIC_CMD,cmdTopic->valuestring,TOPIC_BUFFER_SIZE);
        strlcpy(TOPIC_STATUS,statusTopic->valuestring,TOPIC_BUFFER_SIZE);
        err = ESP_OK;
    } else {
        ESP_LOGE(TAG, "network_config.json needs string fields broker,cmdTopic,statusTopic");
    }

    cJSON_Delete(root);     // frees the strings too, so connect before deleting
    return err;
}


/* ------------------------------------------------------------------------- */
/*  Public API                                                               */
/* ------------------------------------------------------------------------- */

/**
 * @brief  Creates and starts the MQTT client.
 *
 * Installs the default callbacks, loads the configuration, sets up the client with a
 * retained Last Will of "offline" on the status topic (QoS 1), registers
 * mqtt_event_handler() for all events and starts the client task. Call once Wi-Fi has an
 * IP address and after create_tasks().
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
        .broker.address.uri = BROKER_URI,
        .session.last_will = {
            .topic = TOPIC_STATUS,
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