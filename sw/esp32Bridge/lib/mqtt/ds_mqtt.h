/**
 * @file    ds_mqtt.h
 * @brief   Public interface of the MQTT client module.
 *
 * Starts the MQTT client and exposes a table of event callbacks (s_mqttHandle) so other
 * modules can replace the default handlers, for example to parse incoming commands.
 *
 * @author Nhat Nguyen
 */

#ifndef DS_MQTT_H
#define DS_MQTT_H

#include "esp_err.h"
#include "mqtt_client.h"

/** @brief Size of the broker URI and topic name buffers, in bytes (including the terminator). */
#define TOPIC_BUFFER_SIZE 64u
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

typedef struct{
    char cmd[TOPIC_BUFFER_SIZE];
    char status[TOPIC_BUFFER_SIZE];
}mqtt_topics_t;

typedef struct{
    esp_err_t (*onNotifyPublish) (void);
    TaskHandle_t *notify; 
    mqtt_event_handler_t handle;
    mqtt_topics_t topic;
    char broker[BROKER_BUFFER_SIZE];
}ds_mqtt_t ;

/**
 * @brief Active callback table.
 *
 * Filled with the default callbacks by mqtt_app_start(). To replace a handler, assign it
 * after mqtt_app_start() has been called, e.g. `s_mqttHandle.onEventData = my_handler;`.
 */
extern ds_mqtt_t mqtt;


/**
 * @brief  Creates and starts the MQTT client.
 *
 * Installs the default callbacks, loads the broker and topics from the embedded
 * network_config.json, sets up a retained Last Will of "offline" on the status topic
 * and starts the client. On connect it subscribes to the command topic and publishes a
 * retained "online" message. Call once Wi-Fi has an IP address.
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

extern char TOPIC_CMD [];
extern char TOPIC_STATUS [];
#endif // DS_MQTT_H