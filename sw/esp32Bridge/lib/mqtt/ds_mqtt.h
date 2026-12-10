/**
 * @file    ds_mqtt.h
 * @brief   Public interface of the MQTT client module.
 *
 * Starts the MQTT client and exposes the module state `mqtt` (type ::ds_mqtt_t). Other
 * modules fill its callback table (`mqtt.handle`) and optional notify hook before
 * mqtt_app_start() to replace the default handlers, for example to parse incoming
 * commands.
 *
 * @author Nhat Nguyen
 * @note    Comments by Claude (Anthropic).
 *
 * @copyright Copyright (c) 2026 Nhat Nguyen
 *            SPDX-License-Identifier: MIT (full text in workspace/LICENSE)
 */

#ifndef DS_MQTT_H
#define DS_MQTT_H

#include "esp_err.h"
#include "mqtt_client.h"

/** @brief Size of each topic name buffer, in bytes (including the terminator). */
#define TOPIC_BUFFER_SIZE 64u
/** @brief Size of the broker URI buffer, in bytes (including the terminator). */
#define BROKER_BUFFER_SIZE 64u

/**
 * @brief Table of MQTT event callbacks.
 *
 * The event handler calls these on the matching event. A NULL entry is skipped, so
 * a single callback can be replaced (or removed) without touching the others.
 */
typedef struct {
    /** Called when the client connects to the broker. */
    void (*onConnected)     (esp_mqtt_event_handle_t event);
    /** Called when the client loses or closes the connection. */
    void (*onDisconnected)  (esp_mqtt_event_handle_t event);
    /** Called when a message arrives on a subscribed topic. */
    void (*onEventData)     (esp_mqtt_event_handle_t event);
    /** Called when the client reports an error. */
    void (*onError)         (esp_mqtt_event_handle_t event);
}mqtt_event_handler_t;

/** @brief Topic names loaded from network_config.json ("cmdTopic", "statusTopic"). */
typedef struct{
    /** @brief Command topic; subscribed to by the default connect callback. */
    char cmd[TOPIC_BUFFER_SIZE];
    /** @brief Status topic; used for "online"/"offline" (Last Will) and data messages. */
    char status[TOPIC_BUFFER_SIZE];
}mqtt_topics_t;

/** @brief MQTT module state: callbacks, optional notify-driven publisher and configuration. */
typedef struct{
    /**
     * @brief Optional publish hook. If it and ::notify are both set, mqtt_app_start()
     *        creates a task that calls it each time the task is notified.
     */
    esp_err_t (*onNotifyPublish) (void);
    /**
     * @brief Where mqtt_app_start() stores the handle of the notify task, so another
     *        module (e.g. `&SPIpdev.onSPINotify`) can wake it with xTaskNotifyGive().
     */
    TaskHandle_t *notify; 
    /** @brief Event callbacks; see ::mqtt_event_handler_t. */
    mqtt_event_handler_t handle;
    /** @brief Topic names, filled by mqtt_app_start() from the JSON config. */
    mqtt_topics_t topic;
    /** @brief Broker URI, "broker" or "local_broker" from the JSON config (see wifi.isRemote). */
    char broker[BROKER_BUFFER_SIZE];
}ds_mqtt_t ;

/**
 * @brief Module state shared with the application.
 *
 * Set the callbacks you want to replace (and the optional notify hook) before calling
 * mqtt_app_start(), e.g. `mqtt = (ds_mqtt_t){ .handle.onEventData = my_handler };`.
 * mqtt_app_start() loads broker and topics. It is meant to fill empty callbacks with
 * defaults, but currently only onConnected gets one; the others stay NULL (skipped)
 * unless set here (see docs/todo.md).
 */
extern ds_mqtt_t mqtt;


/**
 * @brief  Creates and starts the MQTT client.
 *
 * Installs the default onConnected callback if none was set (the other defaults are
 * not installed, see docs/todo.md), loads the broker and topics from the embedded
 * network_config.json, sets up a retained Last Will of "offline" on the status topic
 * and starts the client. On connect it subscribes to the command topic and publishes a
 * retained "online" message. Call once Wi-Fi has an IP address, after setting any
 * custom callbacks in ::mqtt. If `mqtt.onNotifyPublish` and `mqtt.notify` are set, it
 * also starts the notify-driven publish task.
 *
 * @return
 *   - the error from loading the configuration, if it could not be loaded
 *   - ESP_FAIL  if the client could not be created
 *   - otherwise the result of esp_mqtt_client_start()
 */
esp_err_t mqtt_app_start(void);


/**
 * @brief  Publishes a message to an MQTT topic.
 *
 * Wraps esp_mqtt_client_publish() so other modules can publish without access
 * to the client handle. This call can block on network operations, so avoid it
 * in time-critical tasks. Do not call it from an ISR. MQTT setup must be
 * complete before calling, and the client must not be destroyed during the call.
 *
 * @param[in]  topic   Null-terminated topic string.
 * @param[in]  data    Payload. May be NULL only if len is 0.
 * @param[in]  len     Payload length in bytes. If 0 and data is not NULL, the
 *                     length is taken from strlen(data), so data must be
 *                     null-terminated. Pass the actual length for binary data.
 * @param[in]  qos     Quality of service level: 0, 1 or 2.
 * @param[in]  retain  Nonzero to have the broker retain the message for future
 *                     subscribers, 0 otherwise.
 *
 * @return
 *   - ESP_OK                 if the publish call was accepted (does not confirm delivery)
 *   - ESP_ERR_INVALID_STATE  if the client handle is NULL
 *   - ESP_ERR_INVALID_ARG    if topic is NULL, or data is NULL while len is greater than 0
 *   - ESP_FAIL               if esp_mqtt_client_publish() returned an error
 */
esp_err_t mqtt_publish(const char *topic, const char *data, int len, int qos, int retain);

/** @brief Leftover declaration: not defined or used anywhere; use `mqtt.topic.cmd` instead. */
extern char TOPIC_CMD [];
/** @brief Leftover declaration: not defined or used anywhere; use `mqtt.topic.status` instead. */
extern char TOPIC_STATUS [];
#endif // DS_MQTT_H